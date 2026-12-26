package br.lume.tv;

import android.content.*;
import android.database.Cursor;
import android.content.pm.PackageManager;
import android.graphics.*;
import android.net.Uri;
import android.os.*;
import android.util.LruCache;

import org.json.*;

import java.io.*;
import java.net.*;
import java.security.MessageDigest;
import java.util.*;

// Lume Store: catálogo curado de apps gratuitos/legítimos, com download e instalação reais.
// O catálogo embutido funciona offline; se a preferência "storeCatalogUrl" apontar para um
// JSON remoto (mesmo formato de catalogJson()), ele é baixado, validado e cacheado, com
// fallback automático para o embutido. Ver README, seção "Lume Store".
final class Store {
    static final String[] CATS = {
        "Todos", "Vídeos", "Filmes", "Jogos", "Música", "Utilidades", "Ferramentas"
    };
    static final float[] CATW = {104, 112, 112, 104, 112, 138, 152};
    // Máscaras de categoria. Ferramentas = lojas/ferramentas (F-Droid, Aurora).
    static final int VIDEO = 1, FILM = 2, GAME = 4, MUSIC = 8, UTIL = 16, TOOL = 32;

    static final class App {
        String name, pkg, desc, version, url, sha, sizeLabel, metaLabel;
        int cats, color, glyph;
        long size;
        App(String n, String p, int c, String d, String v, long s, String u, String h,
                int col, int g) {
            name = n; pkg = p; cats = c; desc = d; version = v; size = s;
            url = u; sha = h; color = col; glyph = g;
            sizeLabel = mb(s) + "  •  v" + v;
            metaLabel = "Versão " + v + "  •  " + mb(s) + "  •  Grátis";
        }
    }

    // URLs oficiais verificadas ao vivo (HEAD + download + aapt) em 2026-12-25.
    // Todos com minSdk <= 24 e armeabi-v7a: compatíveis com Android 7.1 / RK3229.
    static App[] embedded() {
        return new App[] {
            new App("SmartTube", "org.smarttube.stable", VIDEO | MUSIC,
                    "YouTube feito para TV, leve e sem anúncios, com controle remoto.",
                    "32.99", 25681348L,
                    "https://github.com/yuliskov/SmartTube/releases/download/32.99s/SmartTube_stable_32.99_armeabi-v7a.apk",
                    "56b88d0f5c572687259b939cc94fdf1043eafce1611a6fde538d175adf87dd14",
                    0xffd92323, R.drawable.tile_youtube),
            new App("NewPipe", "org.schabi.newpipe", VIDEO | MUSIC,
                    "Vídeos e músicas do YouTube sem conta, com reprodução em segundo plano.",
                    "0.29.3", 16980865L,
                    "https://github.com/TeamNewPipe/NewPipe/releases/download/v0.29.3/NewPipe_v0.29.3.apk",
                    "0ab2b9b5103bd3173cb4540f9a2fe660d93a44ac17254e7d13b26d1d8f012192",
                    0xffc62828, R.drawable.tile_video),
            new App("VLC", "org.videolan.vlc", FILM | MUSIC,
                    "Toca praticamente qualquer vídeo e música, de arquivo ou da rede.",
                    "3.6.4", 47194511L,
                    "https://download.videolan.org/pub/videolan/vlc-android/3.6.4/VLC-Android-3.6.4-armeabi-v7a.apk",
                    "e25d663cf393fd8d45e28ae46d86eac06a9846b49612f051de9825eff720d2f4",
                    0xfff57c00, R.drawable.tile_movies),
            new App("Kodi", "org.xbmc.kodi", FILM | VIDEO,
                    "Central de mídia completa para filmes, séries e músicas da sua rede.",
                    "20.5", 71901543L,
                    "https://mirrors.kodi.tv/releases/android/arm/kodi-20.5-Nexus-armeabi-v7a.apk",
                    "3ac58dcae560e45700f662a7b9045895c5cb06f7b54b9d8ef17febc589b44cfe",
                    0xff1e88c7, R.drawable.tile_photo),
            new App("PPSSPP", "org.ppsspp.ppsspp", GAME,
                    "Emulador de PSP. Use só com jogos que você possui de verdade.",
                    "2.0", 47057823L,
                    "https://f-droid.org/repo/org.ppsspp.ppsspp_200000000.apk",
                    "9316139602789912f5bcd15d34e4c8a09c0159d9b5252c5b9c1c930073e2a8f8",
                    0xff3949ab, R.drawable.tile_arcade),
            new App("F-Droid", "org.fdroid.fdroid", UTIL | TOOL,
                    "Loja de apps livres e de código aberto, com milhares de opções.",
                    "2.0.3", 12774751L,
                    "https://f-droid.org/F-Droid.apk",
                    "dac55a0d17b1edf7e7286b48cfbd70c7c52fbb32a00af062c68830a437c47959",
                    0xff7cb342, R.drawable.tile_store),
            new App("Aurora Store", "com.aurora.store", UTIL | TOOL,
                    "Cliente alternativo da Play Store, sem precisar de conta Google.",
                    "4.8.6", 10000518L,
                    "https://f-droid.org/repo/com.aurora.store_78.apk",
                    "83ead2873f1615e4ac87eafcba80dfb3f8c3969849f05faf1bcebeb9c1be2267",
                    0xff00897b, R.drawable.tile_browser),
        };
    }

    final Launcher v;
    final HomeActivity host;
    final Handler ui = new Handler(Looper.getMainLooper());
    final LruCache<Integer, Bitmap> glyphs = new LruCache<>(8);
    final HashSet<String> installedPkgs = new HashSet<>();
    App[] apps = embedded();
    final ArrayList<App> shown = new ArrayList<>();
    int cat, focus, area; // area: 0 categorias, 1 grade, 2 detalhe
    App detail;
    int detailFocus; // 0 botão principal, 1 cancelar/voltar
    long focusTime, openTime, detailTime;
    String netLabel = "", netTime = "";
    List<String> detailLines;
    Bitmap mark;
    final Shader bgFill =
            new LinearGradient(
                    0, 0, 1280, 720,
                    new int[] {0xff0a1734, 0xff0d2148, 0xff071228},
                    new float[] {0, .55f, 1}, Shader.TileMode.CLAMP);
    final Shader cardFill =
            Glass.vertical(
                    new int[] {0xf21d3157, 0xf2162747, 0xf2111f3a}, new float[] {0, .5f, 1});
    final Shader windowFill =
            Glass.vertical(
                    new int[] {0xf2243a63, 0xf21a2c4e, 0xf2142242}, new float[] {0, .5f, 1});
    int prevFocus, prevCat;
    // Download
    volatile boolean downloading, cancel;
    volatile int percent = -1;
    volatile long got;
    String status = "";
    App downloadingApp;
    volatile HttpURLConnection conn;

    Store(Launcher launcher) {
        v = launcher;
        host = v.host;
        filter();
    }

    void open() {
        area = 1;
        detail = null;
        focusTime = openTime = Launcher.now();
        prevFocus = focus;
        refreshInstalled();
        if (mark == null) {
            try {
                mark = BitmapFactory.decodeResource(host.getResources(), R.drawable.mark);
            } catch (Throwable ignored) {
                mark = null;
            }
        }
        for (App a : apps) glyph(a); // decodifica fora do desenho
        netLabel = host.network();
        netTime = v.time;
        v.setContentDescription("Lume Store");
        refreshRemote();
        v.invalidate();
    }

    void filter() {
        shown.clear();
        int mask = cat == 0 ? 0 : cat == 6 ? TOOL : 1 << (cat - 1);
        for (App a : apps) if (cat == 0 || (a.cats & mask) != 0) shown.add(a);
        focus = Math.max(0, Math.min(focus, Math.max(0, shown.size() - 1)));
    }

    // Cache: consultar o PackageManager a cada card/frame custava IPC no desenho.
    boolean installed(App a) {
        return installedPkgs.contains(a.pkg);
    }

    void refreshInstalled() {
        installedPkgs.clear();
        for (App a : apps) {
            try {
                host.getPackageManager().getPackageInfo(a.pkg, 0);
                installedPkgs.add(a.pkg);
            } catch (PackageManager.NameNotFoundException | RuntimeException ignored) {
            }
        }
    }

    boolean animating(long t) {
        return v.progress(t, openTime, 640) < 1
                || v.progress(t, focusTime, 335) < 1
                || area == 2 && v.progress(t, detailTime, 280) < 1;
    }

    // ---- Catálogo remoto (banco de dados) ----
    void refreshRemote() {
        final String url = Safe.getString(
                host.getSharedPreferences("lume", Context.MODE_PRIVATE), "storeCatalogUrl", "");
        if (url == null || url.isEmpty()) return;
        v.art.worker.execute(() -> {
            try {
                String json = fetch(url);
                App[] parsed = parse(json);
                if (parsed.length == 0) return;
                host.getSharedPreferences("lume", Context.MODE_PRIVATE).edit()
                        .putString("storeCatalogCache", json).apply();
                ui.post(() -> { apps = parsed; filter(); v.invalidate(); });
            } catch (Exception ignored) {
                // Sem internet ou JSON inválido: fica o catálogo embutido/cache.
                String cache = Safe.getString(
                        host.getSharedPreferences("lume", Context.MODE_PRIVATE),
                        "storeCatalogCache", "");
                if (!cache.isEmpty()) {
                    try {
                        App[] parsed = parse(cache);
                        if (parsed.length > 0)
                            ui.post(() -> { apps = parsed; filter(); v.invalidate(); });
                    } catch (Exception ignored2) { }
                }
            }
        });
    }

    static String fetch(String url) throws Exception {
        HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection();
        c.setConnectTimeout(8000);
        c.setReadTimeout(8000);
        c.setRequestProperty("User-Agent", "LumeTV-Store");
        try (InputStream in = c.getInputStream();
             ByteArrayOutputStream out = new ByteArrayOutputStream()) {
            byte[] buf = new byte[16384];
            int n;
            while ((n = in.read(buf)) > 0) {
                out.write(buf, 0, n);
                if (out.size() > 512 * 1024) throw new IOException("catálogo grande demais");
            }
            return out.toString("UTF-8");
        } finally {
            c.disconnect();
        }
    }

    // Formato: {"apps":[{"name","pkg","cats":[1,2],"desc","version","size","url","sha256","color"}]}
    static App[] parse(String json) throws Exception {
        JSONArray arr = new JSONObject(json).getJSONArray("apps");
        ArrayList<App> list = new ArrayList<>();
        for (int i = 0; i < arr.length(); i++) {
            JSONObject o = arr.getJSONObject(i);
            String url = o.getString("url");
            if (!url.startsWith("https://")) continue;
            String pkg = o.getString("pkg");
            if (!pkg.matches("[a-zA-Z0-9_]+(\\.[a-zA-Z0-9_]+)+") || pkg.equals("br.lume.tv")
                    || pkg.equals("br.lume.tv.teste") || "Lume Música".equalsIgnoreCase(o.getString("name").trim()))
                continue;
            int cats = 0;
            JSONArray cs = o.optJSONArray("cats");
            if (cs != null) for (int j = 0; j < cs.length(); j++) cats |= cs.optInt(j);
            list.add(new App(o.getString("name"), o.getString("pkg"), cats,
                    o.optString("desc", ""), o.optString("version", ""),
                    o.optLong("size", 0), url, o.optString("sha256", ""),
                    (int) o.optLong("color", 0xff2c6fdb), R.drawable.tile_store));
        }
        return list.toArray(new App[0]);
    }

    // ---- Navegação ----
    void move(int dx, int dy) {
        prevFocus = focus;
        prevCat = cat;
        if (area == 0) {
            if (dx != 0) {
                int next = Math.max(0, Math.min(CATS.length - 1, cat + dx));
                if (next != cat) {
                    cat = next;
                    focus = 0;
                    prevFocus = 0;
                    openTime = Launcher.now();
                    filter();
                }
            } else if (dy > 0) area = 1;
        } else if (area == 1) {
            if (dy < 0 && focus < 4) area = 0;
            else {
                int next = focus + dx + dy * 4;
                if (next >= 0 && next < shown.size()) focus = next;
            }
        } else {
            if (dy != 0 || dx != 0)
                detailFocus = Math.max(0, Math.min(1, detailFocus + dy + dx));
        }
        focusTime = Launcher.now();
        v.invalidate();
    }

    void confirm() {
        if (area == 0) {
            area = 1;
        } else if (area == 1) {
            if (!shown.isEmpty()) {
                detail = shown.get(focus);
                area = 2;
                detailFocus = 0;
                detailTime = Launcher.now();
                detailLines = wrap(detail.desc, 40);
                status = installed(detail) ? "Já instalado nesta TV Box." : "";
            }
        } else if (detail != null) {
            if (detailFocus == 1) {
                if (downloading && downloadingApp == detail) cancelDownload();
                else { area = 1; detail = null; }
            } else if (downloading && downloadingApp == detail) {
                // botão principal durante o download não faz nada; cancelar é o segundo
            } else if (installed(detail)) {
                openApp(detail);
            } else {
                startDownload(detail);
            }
        }
        focusTime = Launcher.now();
        v.invalidate();
    }

    boolean back() {
        if (area == 2) {
            if (downloading && downloadingApp == detail) cancelDownload();
            area = 1;
            detail = null;
            v.invalidate();
            return true;
        }
        return false; // Launcher volta pra home
    }

    boolean point(float x, float y, boolean click) {
        if (area == 2 && detail != null) {
            if (x > 710 && x < 1030 && y > 342 && y < 402) {
                detailFocus = 0;
                if (click) confirm();
                return true;
            }
            if (x > 710 && x < 1030 && y > 418 && y < 472) {
                detailFocus = 1;
                if (click) confirm();
                return true;
            }
            if (click && (x < 190 || x > 1090 || y < 92 || y > 612)) back();
            return true;
        }
        if (click && y > 34 && y < 92 && x > 972 && x < 1036) {
            v.panel(Launcher.FIND);
            return true;
        }
        if (click && y > 34 && y < 92 && x > 1164 && x < 1236) {
            v.panel(Launcher.CONTROLS);
            return true;
        }
        float cx = 64;
        for (int i = 0; i < CATS.length; i++) {
            if (x >= cx && x < cx + CATW[i] && y >= 118 && y < 162) {
                if (cat != i) {
                    cat = i;
                    focus = 0;
                    prevFocus = 0;
                    openTime = Launcher.now();
                    filter();
                }
                area = 0;
                focusTime = Launcher.now();
                if (click) area = 1;
                v.invalidate();
                return true;
            }
            cx += CATW[i] + 14;
        }
        for (int i = firstCard(); i < Math.min(firstCard() + 8, shown.size()); i++) {
            float gx = cardX(i), gy = cardY(i);
            if (x >= gx && x < gx + 272 && y >= gy && y < gy + 216) {
                prevFocus = focus;
                focus = i;
                area = 1;
                focusTime = Launcher.now();
                if (click) confirm();
                v.invalidate();
                return true;
            }
        }
        return true;
    }

    void openApp(App a) {
        Intent i = host.getPackageManager().getLaunchIntentForPackage(a.pkg);
        if (i == null) {
            host.show("Não foi possível abrir " + a.name);
            return;
        }
        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        try {
            host.startActivity(i);
        } catch (RuntimeException e) {
            host.show("Não foi possível abrir " + a.name);
        }
    }

    // ---- Download + instalação ----
    void cancelDownload() {
        cancel = true;
        HttpURLConnection c = conn;
        if (c != null) c.disconnect();
    }

    void startDownload(final App a) {
        if (downloading) {
            status = "Espere o download atual terminar ou cancele.";
            v.invalidate();
            return;
        }
        // Espaço livre: APK + instalação precisam de folga.
        try {
            StatFs fs = new StatFs(host.getFilesDir().getAbsolutePath());
            long free = fs.getAvailableBytes();
            if (a.size > 0 && free < a.size * 2 + 20L * 1024 * 1024) {
                status = "Pouco espaço livre (" + mb(free) + "). Libere espaço e tente de novo.";
                v.invalidate();
                return;
            }
        } catch (RuntimeException ignored) { }
        downloading = true;
        cancel = false;
        downloadingApp = a;
        percent = 0;
        got = 0;
        status = "Baixando " + a.name + "…";
        v.invalidate();
        new Thread(() -> download(a), "lume-store").start();
    }

    private void download(App a) {
        File dir = new File(host.getFilesDir(), "store");
        dir.mkdirs();
        File out = new File(dir, a.pkg + ".apk");
        String error = null;
        try {
            HttpURLConnection c = (HttpURLConnection) new URL(a.url).openConnection();
            conn = c;
            c.setConnectTimeout(15000);
            c.setReadTimeout(30000);
            c.setInstanceFollowRedirects(true);
            c.setRequestProperty("User-Agent", "LumeTV-Store");
            int code = c.getResponseCode();
            if (code != 200) throw new IOException("servidor respondeu " + code);
            long total = c.getContentLength(); // disponível desde a API 1, catálogo como reserva
            if (total <= 0) total = a.size;
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            try (InputStream in = c.getInputStream();
                 OutputStream os = new BufferedOutputStream(new FileOutputStream(out), 65536)) {
                byte[] buf = new byte[65536];
                int n;
                long lastUi = 0;
                while ((n = in.read(buf)) > 0) {
                    if (cancel) throw new IOException("cancelado");
                    os.write(buf, 0, n);
                    digest.update(buf, 0, n);
                    got += n;
                    percent = total > 0 ? (int) Math.min(100, got * 100 / total) : -1;
                    long now = System.currentTimeMillis();
                    if (now - lastUi > 250) {
                        lastUi = now;
                        ui.post(v::invalidate);
                    }
                }
            }
            if (a.size > 0 && got != a.size)
                throw new IOException("download incompleto (" + mb(got) + " de " + mb(a.size) + ")");
            if (a.sha != null && !a.sha.isEmpty()) {
                StringBuilder hex = new StringBuilder();
                for (byte b : digest.digest()) hex.append(String.format("%02x", b));
                if (!hex.toString().equalsIgnoreCase(a.sha))
                    throw new IOException("arquivo não confere com o original (SHA-256)");
            }
        } catch (Exception e) {
            error = cancel ? "Download cancelado." : "Falhou: " + friendly(e);
            out.delete();
        } finally {
            if (conn != null) conn.disconnect();
            conn = null;
        }
        final String err = error;
        ui.post(() -> {
            downloading = false;
            percent = -1;
            if (err != null) {
                status = err;
            } else {
                status = "Download pronto. Abrindo o instalador…";
                install(out, a);
            }
            v.invalidate();
        });
    }

    static String friendly(Exception e) {
        String m = e.getMessage();
        if (e instanceof UnknownHostException || e instanceof ConnectException)
            return "sem internet na TV Box.";
        if (e instanceof SocketTimeoutException) return "a internet demorou demais.";
        return e.getClass().getSimpleName() + (m == null ? "" : " • " + m);
    }

    void install(File apk, App a) {
        // Android 8+: precisa permitir "instalar apps desconhecidos" para o Lume.
        if (SdkCalls.needsInstallPermission(host.getPackageManager())) {
            status = "Permita instalar apps pelo Lume e toque em Instalar de novo.";
            try {
                host.startActivity(new Intent("android.settings.MANAGE_UNKNOWN_APP_SOURCES",
                        Uri.parse("package:" + host.getPackageName())));
            } catch (RuntimeException ignored) {
                host.settings(2);
            }
            return;
        }
        Uri uri = Uri.parse("content://" + host.getPackageName() + ".files/" + apk.getName());
        Intent i = new Intent(Intent.ACTION_VIEW)
                .setDataAndType(uri, "application/vnd.android.package-archive")
                .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION
                        | Intent.FLAG_ACTIVITY_NEW_TASK);
        try {
            host.grantUriPermission("com.android.packageinstaller", uri,
                    Intent.FLAG_GRANT_READ_URI_PERMISSION);
        } catch (RuntimeException ignored) { }
        try {
            host.startActivity(i);
            status = "Confirme a instalação na tela do Android. "
                    + "Se pedir, permita Fontes desconhecidas.";
        } catch (RuntimeException e) {
            status = "Não consegui abrir o instalador. Permita Fontes desconhecidas nos Ajustes.";
        }
    }

    static String mb(long bytes) {
        if (bytes >= 1024L * 1024 * 1024)
            return String.format(Locale.ROOT, "%.1f GB", bytes / 1073741824.0);
        return Math.max(1, Math.round(bytes / 1048576.0)) + " MB";
    }

    Bitmap glyph(App a) {
        Bitmap b = glyphs.get(a.glyph);
        if (b == null) {
            try {
                b = BitmapFactory.decodeResource(host.getResources(), a.glyph);
            } catch (Throwable ignored) {
                b = null;
            }
            if (b != null) glyphs.put(a.glyph, b);
        }
        return b;
    }

    // ---- Desenho (design novo: azul-marinho, vidro escuro, foco azul com molinha) ----
    void draw(float amount, long t) {
        v.color(Glass.fade(Glass.WHITE, amount));
        v.paint.setShader(bgFill);
        v.c.drawRect(0, 0, 1280, 720, v.paint);
        v.paint.setShader(null);
        if (!v.lite) v.bloom(1180, 40, 620, 420, 0xff1d6fd1, .20f * amount);
        float slide = (1 - Launcher.ease(amount)) * 46;
        v.c.save();
        v.c.translate(0, slide);
        header(amount);
        categories();
        if (shown.isEmpty())
            v.center("Nenhum app nesta categoria.", 640, 380, 22, Glass.SOFT);
        for (int i = firstCard(); i < Math.min(firstCard() + 8, shown.size()); i++) card(i, t);
        if (area == 1 && !shown.isEmpty()) focusRing(t);
        v.line(64, 650, 1216, 650, 1, 0x33a9c6e8);
        hint(64, 670, "OK", "Detalhes", "Voltar", "Sair da Store");
        if (area == 2 && detail != null) drawDetail(t);
        v.c.restore();
    }

    void header(float amount) {
        if (mark == null) {
            try {
                mark = BitmapFactory.decodeResource(host.getResources(), R.drawable.mark);
            } catch (Throwable ignored) {
                mark = null;
            }
        }
        v.round(64, 34, 62, 62, 16, 0xff1d6fd1);
        v.outline(64, 34, 62, 62, 16, 1.2f, 0x66bfe0ff);
        v.bitmap(mark, 70, 49, 50, 28, 1);
        v.label("Lume Store", 142, 58, 34, v.strong, Glass.WHITE, -1, 0);
        v.label("Apps gratuitos e leves para a sua TV Box", 144, 86, 17, v.normal,
                0xbdd3eeff, -1, 0);
        if (!v.time.equals(netTime)) {
            netTime = v.time;
            netLabel = host.network();
        }
        // Busca, Wi-Fi, relógio e perfil (canto superior direito).
        topCircle(1004, 63);
        v.outline(999, 58, 13, 13, 7, 2.4f, Glass.WHITE);
        v.line(1009, 68, 1015, 74, 2.6f, Glass.WHITE);
        boolean online = netLabel.equals("Wi-Fi") || netLabel.equals("Cabo");
        topCircle(1064, 63);
        int wifiInk = online ? Glass.WHITE : 0x77ffffff;
        for (int i = 0; i < 3; i++) {
            float r = 5 + i * 5;
            v.color(wifiInk);
            v.paint.setStyle(Paint.Style.STROKE);
            v.paint.setStrokeWidth(2.4f);
            v.box.set(1064 - r, 70 - r, 1064 + r, 70 + r);
            v.c.drawArc(v.box, 225, 90, false, v.paint);
        }
        v.paint.setStyle(Paint.Style.FILL);
        v.disc(1064, 70, 2.2f, wifiInk);
        v.label(v.time, 1132, 64, 23, v.medium, Glass.WHITE, 0, 0);
        topCircle(1200, 63);
        v.disc(1200, 57, 7, Glass.WHITE);
        v.c.save();
        v.path.rewind();
        v.path.addCircle(1200, 63, 23, Path.Direction.CW);
        v.c.clipPath(v.path);
        v.disc(1200, 82, 13, Glass.WHITE);
        v.c.restore();
    }

    void topCircle(float cx, float cy) {
        v.disc(cx, cy, 24, 0xcc1c2f4d);
        v.outline(cx - 24, cy - 24, 48, 48, 24, 1.2f, 0x55a9c6e8);
    }

    void categories() {
        float x = 64;
        for (int i = 0; i < CATS.length; i++) {
            boolean on = cat == i;
            boolean foc = area == 0 && on;
            if (on) {
                if (foc && !v.lite) v.bloom(x + CATW[i] / 2, 140, CATW[i] + 40, 70,
                        0xff35c4ff, .35f);
                v.round(x, 118, CATW[i], 44, 22, Glass.WHITE);
                if (foc) v.outline(x - 1.5f, 116.5f, CATW[i] + 3, 47, 23, 2.4f, 0xff35c4ff);
            } else {
                v.round(x, 118, CATW[i], 44, 22, 0xcc1c2f4d);
                v.outline(x, 118, CATW[i], 44, 22, 1.2f, 0x55a9c6e8);
            }
            v.center(CATS[i], x + CATW[i] / 2, 140, 18, on ? 0xff142042 : 0xddecf4ff);
            x += CATW[i] + 14;
        }
    }

    int firstCard() { return (focus / 8) * 8; }
    float cardX(int i) { return 64 + (i % 4) * 293; }
    float cardY(int i) { return 184 + ((i % 8) / 4) * 232; }

    void card(int i, long t) {
        App a = shown.get(i);
        float x = cardX(i), y = cardY(i);
        float enter = Launcher.ease(v.progress(t, openTime + (i % 8) * 35L, 320));
        float dy = (1 - enter) * 22;
        boolean foc = area == 1 && i == focus;
        v.c.save();
        v.c.translate(x + 136, y + 84 + dy);
        float scale = (.97f + .03f * enter) * (foc ? 1.015f : 1);
        v.c.scale(scale, scale);
        v.c.translate(-136, -84);
        v.shader(cardFill, 0, 0, 272, 168, 18, false, 1);
        v.outline(0, 0, 272, 168, 18, 1.2f, foc ? 0x8835c4ff : 0x44a9c6e8);
        if (!v.lite) v.bloom(136, 84, 190, 150, a.color, .30f);
        Bitmap g = glyph(a);
        if (g != null) v.bitmap(g, 84, 32, 104, 104, 1);
        if (installed(a)) {
            v.round(176, 12, 84, 28, 14, 0xcc33455f);
            v.center("Instalado", 218, 26, 13.5f, 0xddecf4ff);
        }
        if (downloading && downloadingApp == a) {
            v.round(16, 146, 240, 7, 3.5f, 0x44ffffff);
            if (percent > 0) v.round(16, 146, 240 * percent / 100f, 7, 3.5f, 0xff35c4ff);
        }
        v.c.restore();
        v.label(a.name, x + 2, y + 192 + dy, 21, v.medium, Glass.WHITE, -1, 268);
        v.label(a.sizeLabel, x + 2, y + 216 + dy, 15, v.normal, 0xa9c0ddff, -1, 268);
    }

    // Anel de foco que desliza com molinha do card anterior para o atual.
    void focusRing(long t) {
        float f = v.pop(v.progress(t, focusTime, 335));
        int from = Math.max(0, Math.min(prevFocus, shown.size() - 1));
        if (from / 8 != focus / 8) from = focus;
        float x = cardX(from) + (cardX(focus) - cardX(from)) * f;
        float enter = Launcher.ease(v.progress(t, openTime + (focus % 8) * 35L, 320));
        float y = cardY(from) + (cardY(focus) - cardY(from)) * f + (1 - enter) * 22;
        if (!v.lite) v.bloom(x + 136, y + 84, 330, 225, 0xff35c4ff, .30f);
        v.outline(x - 2, y - 2, 276, 172, 20, 3, 0xff35c4ff);
        v.disc(x + 248, y + 144, 11, 0xff35c4ff);
        v.line(x + 243, y + 144, x + 247, y + 148, 2.4f, Glass.WHITE);
        v.line(x + 247, y + 148, x + 254, y + 139, 2.4f, Glass.WHITE);
    }

    void hint(float x, float y, String k1, String t1, String k2, String t2) {
        float cx = keyCap(x, y, k1);
        v.label(t1, cx + 9, y, 16, v.normal, 0xa9c0ddff, -1, 0);
        cx += 9 + t1.length() * 8.6f + 16;
        v.disc(cx, y, 2, 0x88a9c0dd);
        cx = keyCap(cx + 14, y, k2);
        v.label(t2, cx + 9, y, 16, v.normal, 0xa9c0ddff, -1, 0);
    }

    float keyCap(float x, float y, String key) {
        float w = key.length() * 9.5f + 16;
        v.outline(x, y - 13, w, 26, 7, 1.2f, 0x77a9c6e8);
        v.center(key, x + w / 2, y, 14, 0xddecf4ff);
        return x + w;
    }

    void drawDetail(long t) {
        App a = detail;
        // Fundo escurecido + fog pré-renderizado (sem blur em tempo real).
        v.c.drawColor(0xcc030b1e);
        if (v.art.fog[v.theme] != null)
            v.bitmap(v.art.fog[v.theme], 0, 0, 1280, 720, .45f);
        float enter = Launcher.ease(v.progress(t, detailTime, 280));
        float x = 190, y = 92 + (1 - enter) * 26, w = 900, h = 520;
        if (!v.lite) v.bloom(640, y + h / 2, 980, 600, 0xff1d6fd1, .22f);
        v.shader(windowFill, x, y, w, h, 28, false, 1);
        v.outline(x, y, w, h, 28, 1.4f, 0x66a9c6e8);
        // Ícone grande à esquerda.
        if (!v.lite) v.bloom(x + 150, y + 140, 280, 240, a.color, .38f);
        Bitmap g = glyph(a);
        if (g != null) v.bitmap(g, x + 56, y + 44, 188, 188, 1);
        v.label(a.name, x + 56, y + 272, 34, v.strong, Glass.WHITE, -1, 420);
        v.label(a.metaLabel, x + 56, y + 304, 17, v.normal, 0xbdd3eeff, -1, 420);
        float dy = y + 342;
        if (detailLines != null)
            for (String line : detailLines) {
                v.label(line, x + 56, dy, 19, v.normal, Glass.WHITE, -1, 420);
                dy += 27;
            }
        boolean isDown = downloading && downloadingApp == a;
        if (isDown) {
            String pct = percent >= 0 ? percent + "%" : mb(got);
            v.label("Baixando… " + pct, x + 56, y + 448, 18, v.medium, Glass.WHITE, -1, 420);
            v.round(x + 56, y + 464, 400, 9, 4.5f, 0x33ffffff);
            if (percent > 0)
                v.round(x + 56, y + 464, 400 * percent / 100f, 9, 4.5f, 0xff35c4ff);
            v.label(mb(got) + (a.size > 0 ? " de " + mb(a.size) : ""),
                    x + 56, y + 492, 15, v.normal, 0xa9c0ddff, -1, 420);
        } else if (!status.isEmpty()) {
            v.label(status, x + 56, y + 470, 16, v.normal, 0xffe9a8ff, -1, 420);
        }
        // Botões à direita.
        String main = isDown ? "Baixando… " + (percent >= 0 ? percent + "%" : mb(got))
                : installed(a) ? "Abrir" : "Baixar";
        button(x + 520, y + 250, 320, 60, main, detailFocus == 0);
        button(x + 520, y + 326, 320, 54, isDown ? "Cancelar download" : "Voltar",
                detailFocus == 1);
        hint(x + 548, y + 420, "OK", "Confirmar", "Voltar", "Fechar");
    }

    void button(float x, float y, float w, float h, String text, boolean foc) {
        if (foc) {
            if (!v.lite) v.bloom(x + w / 2, y + h / 2, w + 60, h + 44, 0xff35c4ff, .38f);
            v.round(x, y, w, h, h / 2, Glass.WHITE);
            v.outline(x - 1.5f, y - 1.5f, w + 3, h + 3, h / 2, 2.4f, 0xff35c4ff);
        } else {
            v.round(x, y, w, h, h / 2, 0xcc24365a);
            v.outline(x, y, w, h, h / 2, 1.2f, 0x55a9c6e8);
        }
        v.center(text, x + w / 2, y + h / 2, 20, foc ? 0xff142042 : Glass.WHITE);
    }

    static List<String> wrap(String s, int max) {
        ArrayList<String> lines = new ArrayList<>();
        StringBuilder cur = new StringBuilder();
        for (String word : s.split(" ")) {
            if (cur.length() + word.length() + 1 > max && cur.length() > 0) {
                lines.add(cur.toString());
                cur.setLength(0);
            }
            if (cur.length() > 0) cur.append(' ');
            cur.append(word);
        }
        if (cur.length() > 0) lines.add(cur.toString());
        return lines;
    }

    // Serve os APKs baixados para o instalador sem FileProvider do AndroidX.
    public static final class Files extends ContentProvider {
        public boolean onCreate() { return true; }
        public Cursor query(Uri u, String[] p, String s, String[] a, String o) { return null; }
        public String getType(Uri u) { return "application/vnd.android.package-archive"; }
        public Uri insert(Uri u, ContentValues v) { return null; }
        public int delete(Uri u, String s, String[] a) { return 0; }
        public int update(Uri u, ContentValues v, String s, String[] a) { return 0; }
        public ParcelFileDescriptor openFile(Uri uri, String mode)
                throws FileNotFoundException {
            String name = uri.getLastPathSegment();
            if (name == null || name.contains("/") || name.contains(".."))
                throw new FileNotFoundException("arquivo inválido");
            File f = new File(new File(getContext().getFilesDir(), "store"), name);
            return ParcelFileDescriptor.open(f, ParcelFileDescriptor.MODE_READ_ONLY);
        }
    }
}
