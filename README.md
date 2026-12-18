# Vr Clip Studio

Protótipo original em português para transformar vídeos longos em clipes verticais, quadrados ou horizontais. A interface foi criada para este projeto; a referência visual não foi copiada.

## O que está funcionando

- Colar links de YouTube (`watch`, `youtu.be`, `shorts` e `embed`).
- Analisar metadados e legendas quando disponíveis.
- Revisar uma seleção de momentos antes da renderização.
- Gerar MP4s com `yt-dlp` + `ffmpeg`.
- Escolher duração, quantidade, formato, enquadramento, legendas, limpeza, edição e exportação.
- Enviar e processar arquivos MP4, MOV e WebM locais.
- Testar o fluxo completo com um vídeo de demonstração gerado localmente.
- Pré-visualizar e baixar os clipes, com tema claro/escuro e layout responsivo.

## Executar localmente

```bash
npm install
npm run dev
```

Abra `http://localhost:3000`. Para testar sem acessar o YouTube, clique em **Testar demonstração**.

```bash
npm run typecheck
npm run build
npm run start
```

## APIs

- `POST /api/analyze` — analisa um link do YouTube ou a demonstração.
- `POST /api/upload/analyze` — lê metadados de um arquivo enviado.
- `POST /api/clips` — renderiza os clipes selecionados.
- `GET /api/media/:id` — entrega arquivos temporários quando não são retornados inline.
- `GET /api/health` — verifica o serviço e o FFmpeg.

## Limitações deste protótipo

A seleção inicial usa a transcrição quando disponível e, na ausência dela, um método heurístico de ritmo e gancho. Detecção de rostos, B-roll real, remoção automática de vícios de fala e publicação no WhatsApp/YouTube ficam para as próximas iterações. Os controles dessas etapas estão preservados no painel para orientar a evolução do produto.

O Vercel usa funções serverless e armazenamento temporário. Arquivos pequenos são retornados inline; para projetos grandes e uma biblioteca persistente, o próximo passo é adicionar uma fila de processamento e armazenamento de objetos (por exemplo, Vercel Blob ou S3). Nenhum vídeo é publicado automaticamente.

Use somente vídeos que você tenha permissão para processar e respeite os termos das plataformas.

## Technologies

- Interface: Next.js, React e TypeScript.
- Download/metadados: `yt-dlp`.
- Cortes e renderização: FFmpeg.
