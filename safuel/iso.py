"""Leitura e troca de arquivos dentro da ISO do PS2 — ISO9660 puro, sem deps.

Por que isso existe: no iPhone (ARMSX2/Play!/Provenance) mod de script tem que
estar **dentro da ISO**, porque não dá para rodar um processo externo enquanto o
jogo roda. Este módulo é o que permite fazer o serviço no próprio celular
(a-Shell/Pythonista), sem IMG Tool/Apache no Windows.

Estratégia de escrita: **substituição no lugar** (*in-place*).

* o arquivo novo é gravado exatamente no mesmo LBA do antigo;
* o tamanho no registro de diretório (ISO9660) é atualizado;
* o resto dos setores é preenchido com zeros.

Isso é o que o PS2 gosta: nenhum LBA se move, nenhuma tabela é refeita, e o
tamanho nunca cresce (o `SLUS_xxx` do jogo valida tamanho de vários arquivos —
um `main.scm` maior pode travar o boot). Se o arquivo novo for maior que o
original, o comando **falha de propósito** em vez de corromper a imagem.
"""

from __future__ import annotations

import hashlib
import struct
from dataclasses import dataclass
from pathlib import Path
from typing import BinaryIO, Iterable, List, Optional, Tuple

SECTOR = 2048
#: tipos de descritor de volume
VD_PRIMARY = 1
VD_SUPPLEMENTARY = 2  # Joliet
VD_TERMINATOR = 255


class IsoError(RuntimeError):
    """ISO inválida ou operação recusada."""


@dataclass
class IsoEntry:
    """Um arquivo ou diretório dentro da ISO."""

    path: str  # caminho "completo", ex: DATA/MAIN.SCM
    name: str
    lba: int
    size: int
    is_dir: bool
    #: posição (em bytes) do campo de tamanho dentro do registro de diretório
    size_field_offset: int = -1
    #: posição (em bytes) do campo LBA dentro do registro de diretório
    lba_field_offset: int = -1
    #: árvore de onde a entrada veio: "" (ISO9660 primária) ou "_joliet"
    track: str = ""
    system: bool = False

    @property
    def sectors(self) -> int:
        return (self.size + SECTOR - 1) // SECTOR

    @property
    def offset(self) -> int:
        return self.lba * SECTOR

    def __str__(self) -> str:
        kind = "dir " if self.is_dir else "arq "
        tag = "" if self.track == "" else f" [{self.track.strip('_')}]"
        return f"{kind}{self.size:>10,}  LBA {self.lba:>8}  {self.path}{tag}"


def _u32(b: bytes, offset: int) -> int:
    """Inteiro de 32 bits little-endian dentro de um campo both-endian."""
    return struct.unpack_from("<I", b, offset)[0]


def _clean_name(raw: bytes, track: str = "") -> str:
    if track == "_joliet":
        name = raw.decode("utf-16-be", "replace")
    else:
        name = raw.decode("latin-1")
    name = name.replace("\x00", "").strip()
    if ";" in name:  # remove a versão ";1"
        name = name.split(";", 1)[0]
    if name.endswith("."):
        name = name[:-1]
    return name


class IsoImage:
    """Abre a ISO em modo leitura, com escrita opcional no lugar."""

    def __init__(self, path: Path, writable: bool = False) -> None:
        self.path = Path(path)
        self.writable = writable
        self._fh: Optional[BinaryIO] = None
        self._size = self.path.stat().st_size if self.path.exists() else 0
        self.volume_id = ""
        self.entries: List[IsoEntry] = []
        # (lba do diretório raiz, tamanho do diretório raiz, trilha: "" ou "_joliet")
        self._trees: List[Tuple[int, int, str]] = []

    # -- ciclo --------------------------------------------------------------
    def __enter__(self) -> "IsoImage":
        self.open()
        return self

    def __exit__(self, *exc) -> None:
        self.close()

    def open(self) -> "IsoImage":
        if self._fh is not None:
            return self  # idempotente: abrir duas vezes não duplica a árvore
        if not self.path.exists():
            raise IsoError(f"ISO não encontrada: {self.path}")
        if self.path.stat().st_size < 16 * SECTOR:
            raise IsoError("arquivo pequeno demais para ser uma ISO de PS2")
        mode = "r+b" if self.writable else "rb"
        try:
            self._fh = self.path.open(mode)
        except OSError as exc:
            raise IsoError(f"não consegui abrir a ISO ({exc})") from exc
        self._size = self.path.stat().st_size
        self._read_volume_descriptors()
        self.entries = []
        for root_lba, root_size, track in self._trees:
            self._walk(root_lba, root_size, "", track)
        return self

    def close(self) -> None:
        if self._fh is not None:
            self._fh.close()
            self._fh = None

    # -- baixo nível --------------------------------------------------------
    def _read_at(self, offset: int, size: int) -> bytes:
        assert self._fh is not None
        self._fh.seek(offset)
        data = self._fh.read(size)
        if len(data) != size:
            raise IsoError(f"leitura curta em 0x{offset:X} (ISO truncada?)")
        return data

    def _write_at(self, offset: int, data: bytes) -> None:
        if not self.writable or self._fh is None:
            raise IsoError("ISO aberta só para leitura")
        self._fh.seek(offset)
        self._fh.write(data)

    def _read_volume_descriptors(self) -> None:
        self._trees.clear()
        track_names = {VD_PRIMARY: "", VD_SUPPLEMENTARY: "_joliet"}
        for index in range(16, 16 + 32):
            sector = self._read_at(index * SECTOR, SECTOR)
            vd_type = sector[0]
            if sector[1:6] != b"CD001":
                raise IsoError("não parece uma ISO9660 (falta a assinatura CD001)")
            if vd_type == VD_TERMINATOR:
                break
            if vd_type not in track_names:
                continue
            if vd_type == VD_PRIMARY:
                self.volume_id = sector[40:72].decode("latin-1").strip()
            root = sector[156:190]
            root_lba = _u32(root, 2)
            root_size = _u32(root, 10)
            self._trees.append((root_lba, root_size, track_names[vd_type]))
        if not self._trees:
            raise IsoError("nenhum descritor de volume primário encontrado")

    def _walk(self, dir_lba: int, dir_size: int, prefix: str, track: str) -> None:
        """Percorre um diretório ISO9660 sabendo exatamente onde ele termina."""
        offset = dir_lba * SECTOR
        consumed = 0
        while consumed < dir_size:
            sector = self._read_at(offset + consumed, SECTOR)
            pos = 0
            while pos < SECTOR:
                length = sector[pos]
                if length == 0:
                    break  # resto do setor é padding
                if pos + length > SECTOR or length < 33:
                    break  # registro malformado: para por segurança
                record = sector[pos : pos + length]
                lba = _u32(record, 2)
                size = _u32(record, 10)
                flags = record[25]
                ext_attr = record[1]
                name_len = record[32]
                raw_name = record[33 : 33 + name_len]
                name = _clean_name(raw_name, track)
                is_dir = bool(flags & 0x02)
                if name in ("", "\x00", "\x01") or raw_name[:1] in (b"\x00", b"\x01"):
                    pos += length
                    continue
                full = f"{prefix}{name}"
                self.entries.append(
                    IsoEntry(
                        path=full,
                        name=name,
                        lba=lba,
                        size=size,
                        is_dir=is_dir,
                        size_field_offset=offset + consumed + pos + 10,
                        lba_field_offset=offset + consumed + pos + 2,
                        track=track,
                        system=bool(ext_attr),
                    )
                )
                if is_dir:
                    self._walk(lba, size, full + "/", track)
                pos += length
            consumed += SECTOR

    # -- API ----------------------------------------------------------------
    def find(self, path: str) -> Optional[IsoEntry]:
        wanted = _normalize(path)
        fallback: Optional[IsoEntry] = None
        for entry in self.entries:
            if _normalize(entry.path) != wanted:
                continue
            if entry.track == "":
                return entry  # ISO9660 primária: é o que o PS2 lê
            fallback = fallback or entry
        return fallback

    def find_all(self, path: str) -> List[IsoEntry]:
        wanted = _normalize(path)
        return [e for e in self.entries if _normalize(e.path) == wanted]

    def files(self) -> Iterable[IsoEntry]:
        return (e for e in self.entries if not e.is_dir)

    def read_file(self, entry: IsoEntry) -> bytes:
        if entry.is_dir:
            raise IsoError(f"{entry.path} é um diretório")
        return self._read_at(entry.offset, entry.size)

    def extract(self, path: str, destination: Path) -> Path:
        entry = self.find(path)
        if entry is None:
            raise IsoError(f"{path} não existe na ISO")
        data = self.read_file(entry)
        destination = Path(destination)
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_bytes(data)
        return destination

    def replace(self, path: str, data: bytes, pad: bytes = b"\x00") -> List[IsoEntry]:
        """Troca um arquivo no lugar. Recusa crescer (ver docstring do módulo)."""
        if not self.writable:
            raise IsoError("abra a ISO com writable=True")
        entries = self.find_all(path)
        if not entries:
            raise IsoError(f"{path} não existe na ISO")
        primary = entries[0]
        if primary.is_dir:
            raise IsoError(f"{path} é um diretório")
        if len(data) > primary.size:
            raise IsoError(
                f"{data} bytes não cabem: o original tem {primary.size} bytes "
                f"(+{len(data) - primary.size} maior). O PS2 valida tamanho de arquivo: "
                "reduza o script (remova código morto) ou refaça o arquivo."
            )
        capacity = primary.sectors * SECTOR
        payload = data + pad * (capacity - len(data))
        self._write_at(primary.offset, payload)
        # atualiza o campo de tamanho em todos os registros (ISO9660 + Joliet)
        for entry in entries:
            self._write_at(entry.size_field_offset, _both_u32(len(data)))
            entry.size = len(data)
        self.flush()
        return entries

    def flush(self) -> None:
        if self._fh is not None:
            self._fh.flush()

    # -- verificação --------------------------------------------------------
    def verify(self, path: str, expected: bytes) -> bool:
        """Relê do disco e compara com o hash esperado."""
        self.flush()
        entry = self.find(path)
        if entry is None or entry.size != len(expected):
            return False
        data = self.read_file(entry)
        return hashlib.sha256(data).digest() == hashlib.sha256(expected).digest()

    def summary(self) -> str:
        files = [e for e in self.entries if not e.is_dir]
        total = sum(e.size for e in files)
        return (
            f"{self.path.name}: '{self.volume_id}' · {len(files)} arquivos · "
            f"{total / (1024 * 1024):.1f} MB · {self._size / (1024 * 1024 * 1024):.2f} GB"
        )


def _both_u32(value: int) -> bytes:
    """Campo ISO9660 "both-endian": 4 bytes LE + 4 bytes BE."""
    return struct.pack("<I", value) + struct.pack(">I", value)


def _normalize(path: str) -> str:
    cleaned = path.replace("\\", "/").strip().strip("/")
    while "//" in cleaned:
        cleaned = cleaned.replace("//", "/")
    return cleaned.upper()


def open_iso(path, writable: bool = False) -> IsoImage:
    return IsoImage(Path(path), writable=writable).open()


def list_tree(iso: IsoImage, prefix: str = "") -> List[str]:
    prefix = _normalize(prefix)
    lines = []
    for entry in iso.entries:
        if prefix and not _normalize(entry.path).startswith(prefix):
            continue
        lines.append(str(entry))
    return lines


def dir_record_size(iso: IsoImage, path: str) -> Optional[int]:
    """Lê o tamanho gravado no registro de diretório (para conferir a troca)."""
    entry = iso.find(path)
    return None if entry is None else entry.size
