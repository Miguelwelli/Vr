"""Testes do leitor/patcher ISO9660 (a parte que roda no iPhone).

Monta uma ISO "de mentira" com a mesma cara de um disco de PS2
(SYSTEM.CNF, SLUS_209.46, DATA/MAIN.SCM, DATA/SCRIPT.IMG) e exercita
listar/extrair/substituir sem mover nenhum LBA.
"""

from __future__ import annotations

import hashlib
import io

import pytest

pycdlib = pytest.importorskip("pycdlib")

from safuel.iso import IsoError, SECTOR, open_iso

MAIN_SCM = b"SCM!" + b"\x11" * (3 * SECTOR)
SCRIPT_IMG = b"IMG!" + b"\x22" * (2 * SECTOR)


def build_iso(path):
    """Cria a ISO de teste com pycdlib (usado só em desenvolvimento)."""
    iso = pycdlib.PyCdlib()
    iso.new(interchange_level=1, joliet=3, vol_ident="GTA_SA_TESTE")
    iso.add_fp(_BytesIO(b"BOOT2 = cdrom0:\\SLUS_209.46;1\r\n"), len(b"BOOT2 = cdrom0:\\SLUS_209.46;1\r\n"), "/SYSTEM.CNF;1")
    payload = b"\x7fELF" + b"\x00" * 4096
    iso.add_fp(_BytesIO(payload), len(payload), "/SLUS_209.46;1")
    iso.add_directory("/DATA")
    iso.add_fp(_BytesIO(MAIN_SCM), len(MAIN_SCM), "/DATA/MAIN.SCM;1")
    iso.add_fp(_BytesIO(SCRIPT_IMG), len(SCRIPT_IMG), "/DATA/SCRIPT.IMG;1")
    iso.write(str(path))
    iso.close()
    return path


class _BytesIO(io.BytesIO):
    """BytesIO com atributo ``mode`` (o pycdlib exige um objeto "binário")."""

    mode = "rb"


@pytest.fixture()
def iso_path(tmp_path):
    return build_iso(tmp_path / "gta.iso")


def test_lists_files_like_a_ps2_disc(iso_path):
    with open_iso(iso_path) as iso:
        paths = {e.path for e in iso.entries}
        assert "SYSTEM.CNF" in paths
        assert "SLUS_209.46" in paths
        assert "DATA" in paths
        assert "DATA/MAIN.SCM" in paths
        assert "DATA/SCRIPT.IMG" in paths
        assert iso.volume_id.startswith("GTA_SA")


def test_extract_matches_source(iso_path, tmp_path):
    with open_iso(iso_path) as iso:
        out = iso.extract("data/main.scm", tmp_path / "main.scm")  # minúsculo de propósito
    assert out.read_bytes() == MAIN_SCM


def test_entry_geometry(iso_path):
    with open_iso(iso_path) as iso:
        entry = iso.find("DATA/MAIN.SCM")
        assert entry.size == len(MAIN_SCM)
        assert entry.sectors == 4  # 6148 bytes -> 4 setores de 2048
        assert entry.offset % SECTOR == 0


def test_replace_smaller_in_place(iso_path):
    new_data = b"SCM2" + b"\x33" * 100
    with open_iso(iso_path, writable=True) as iso:
        before = {e.path: e.lba for e in iso.entries}
        iso.replace("DATA/MAIN.SCM", new_data)
        assert iso.verify("DATA/MAIN.SCM", new_data)
        after = {e.path: e.lba for e in iso.entries}
        assert before == after  # nenhum LBA se moveu
    with open_iso(iso_path) as iso:
        assert iso.find("DATA/MAIN.SCM").size == len(new_data)
        assert iso.read_file(iso.find("DATA/MAIN.SCM")) == new_data
        # o resto do disco continua intacto
        assert iso.read_file(iso.find("DATA/SCRIPT.IMG")) == SCRIPT_IMG


def test_replace_same_size(iso_path):
    new_data = b"SCM?" + b"\x44" * (3 * SECTOR - 4)
    with open_iso(iso_path, writable=True) as iso:
        iso.replace("DATA/MAIN.SCM", new_data)
        assert iso.verify("DATA/MAIN.SCM", new_data)


def test_replace_refuses_to_grow(iso_path):
    too_big = MAIN_SCM + b"\x00" * SECTOR
    with open_iso(iso_path, writable=True) as iso:
        with pytest.raises(IsoError) as exc:
            iso.replace("DATA/MAIN.SCM", too_big)
    assert "não cabem" in str(exc.value)
    with open_iso(iso_path) as iso:
        assert iso.read_file(iso.find("DATA/MAIN.SCM")) == MAIN_SCM  # nada foi escrito


def test_replace_unknown_file(iso_path):
    with open_iso(iso_path, writable=True) as iso:
        with pytest.raises(IsoError):
            iso.replace("DATA/NAO_EXISTE.SCM", b"x")


def test_readonly_cannot_write(iso_path):
    with open_iso(iso_path) as iso:
        with pytest.raises(IsoError):
            iso.replace("DATA/MAIN.SCM", b"x")


def test_sha_after_patch(iso_path):
    new_data = b"novo-script" * 10
    with open_iso(iso_path, writable=True) as iso:
        iso.replace("DATA/MAIN.SCM", new_data)
    with open_iso(iso_path) as iso:
        data = iso.read_file(iso.find("DATA/MAIN.SCM"))
    assert hashlib.sha256(data).hexdigest() == hashlib.sha256(new_data).hexdigest()


def test_not_an_iso(tmp_path):
    bogus = tmp_path / "bogus.iso"
    bogus.write_bytes(b"\x00" * (20 * SECTOR))
    with pytest.raises(IsoError):
        open_iso(bogus)
