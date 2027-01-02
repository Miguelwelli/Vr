# 📱 Arena TV — app Android TV (APK de exemplo)

App Kotlin mínimo (só WebView, zero dependências) que abre o painel Arena TV
em tela cheia na TV Box.

## Compilar

**Jeito fácil (sem instalar nada):** o GitHub Actions compila pra você —
aba **Actions → Build APK da Arena TV → Artifacts → ArenaTV-APK-debug**.

**No seu PC (Android Studio):**

1. Abra esta pasta (`android-tv/`) no Android Studio.
2. O padrão é **sem PC**: `DEFAULT_URL` vazio em `app/build.gradle.kts` → o app
   abre o painel embutido (`src/main/assets/`) e lê o progresso da nuvem.
   Depois de mexer em `public/`, rode `node scripts/sync-dashboard-assets.js`
   pra atualizar os assets. (Só preencha `DEFAULT_URL` com um endereço, ex.
   `http://192.168.0.10:8080/`, se quiser o modo servidor local.)
3. **Run ▶** num emulador de TV ou na sua TV Box com depuração USB/rede.

**Pela linha de comando** (precisa do JDK 17 + Android SDK):

```bash
gradle wrapper --gradle-version 8.7   # gera ./gradlew (uma vez)
./gradlew assembleDebug
# APK em: app/build/outputs/apk/debug/app-debug.apk
```

## Instalar na TV Box

Veja o passo a passo completo em `../docs/COMO-INSTALAR-TV-BOX.md`.
Resumo: baixe o APK do artifact (ou `app-debug.apk` da pasta acima), copie
pra TV Box (pendrive ou Send files to TV), libere "instalar apps
desconhecidos" e instale. Dentro do app, botão **MENU** do controle troca o
endereço do servidor.

## Detalhes técnicos

- `minSdk 21` (Android 5.0+) — roda em TV Box simples;
- categoria `LEANBACK_LAUNCHER` + `android:banner` → aparece na home de TV;
- `usesCleartextTraffic=true` porque o servidor roda em HTTP na LAN (exemplo);
- tela de erro com retry automático a cada 15s se o servidor estiver desligado;
- ícone/banner gerados por `../scripts/gerar-icones.py` (Pillow).
