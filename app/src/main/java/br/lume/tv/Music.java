package br.lume.tv;

import android.app.AlertDialog;
import android.content.*;
import android.graphics.*;
import android.net.Uri;
import android.os.*;
import android.util.LruCache;
import android.view.*;
import android.webkit.*;
import android.widget.FrameLayout;

import java.io.*;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.concurrent.*;

/** Uma WebView por Activity. O áudio fica na mesma página ao voltar ao Dock. */
final class Music {
    private static final String PAGE = "file:///android_asset/lume-musica/index.html";
    private final HomeActivity host;
    private final FrameLayout root;
    private final Handler ui = new Handler(Looper.getMainLooper());
    private final ThreadPoolExecutor images = new ThreadPoolExecutor(0, 1, 12, TimeUnit.SECONDS,
            new ArrayBlockingQueue<Runnable>(1), new ThreadPoolExecutor.DiscardOldestPolicy());
    private final LruCache<String, Bitmap> covers = new LruCache<String, Bitmap>(768 * 1024) {
        @Override protected int sizeOf(String key, Bitmap value) { return value.getByteCount(); }
    };
    private final MusicCatalog catalog = new MusicCatalog((id, json, error) -> {
        // Apenas uma string JSON, nunca trate conteúdo do catálogo como código.
        String quoted = json == null ? "null" : org.json.JSONObject.quote(json)
                .replace("\u2028","\\u2028").replace("\u2029","\\u2029");
        evaluateData("window.LumeData&&LumeData(" + id + "," + quoted + ","
                + org.json.JSONObject.quote(error) + ")");
    });
    private WebView web;
    private boolean destroyed, ready, everPlayed, promptOpen, initialized, retryInit;
    private String coverPath = "";
    private String pendingKey;
    private int trackIndex = -1;
    private volatile int coverVersion;
    private ValueCallback<Uri[]> fileCallback;
    boolean visible, playing;
    String title = "", subtitle = "", caption = "";
    float position, duration, coverFocus = .5f;
    Bitmap cover;

    Music(HomeActivity host, FrameLayout root) {
        this.host = host;
        this.root = root;
    }

    private final Runnable watchdog = () -> {
        if (!ready && !destroyed) failure("TimeoutException • A interface não iniciou em 20 s.");
    };

    private void failure(String reason) {
        if (destroyed || host.isFinishing() || promptOpen) return;
        ui.removeCallbacks(watchdog);
        if (!ready) retryInit = true;
        String text = reason == null ? "Erro no player" : reason;
        text = text.substring(0, Math.min(text.length(), 380));
        if (!visible) { host.show("Lume Música • " + text); return; }
        promptOpen = true;
        try {
            AlertDialog d = new AlertDialog.Builder(host)
                    .setTitle("Lume Música • Android API " + Build.VERSION.SDK_INT)
                    .setMessage(text + "\n\nFotografe a mensagem se o problema se repetir.")
                    .setPositiveButton("Voltar ao menu", (dialog, id) -> hide())
                    .setOnCancelListener(dialog -> hide()).create();
            d.setOnDismissListener(dialog -> promptOpen = false);
            d.show();
        } catch (RuntimeException ex) {
            promptOpen = false;
            host.show(text);
            hide();
        }
    }

    private void ensureWeb() {
        if (web != null || destroyed) return;
        web = new WebView(host);
        web.setBackgroundColor(0xff101e2a);
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setMediaPlaybackRequiresUserGesture(false);
        // O WebView ainda permite android_asset. A interface não precisa ler arquivos
        // arbitrários. O seletor usa as URIs concedidas pelo sistema.
        s.setAllowFileAccess(false);
        s.setAllowFileAccessFromFileURLs(false);
        s.setAllowUniversalAccessFromFileURLs(false);
        s.setMixedContentMode(WebSettings.MIXED_CONTENT_NEVER_ALLOW);
        s.setGeolocationEnabled(false);
        s.setUseWideViewPort(true);
        s.setTextZoom(100);
        s.setCacheMode(WebSettings.LOAD_DEFAULT);
        web.setOverScrollMode(View.OVER_SCROLL_NEVER);
        web.setHorizontalScrollBarEnabled(false);
        web.setVerticalScrollBarEnabled(false);
        // A janela já é acelerada. Não fixe outra textura de tela inteira.
        web.addJavascriptInterface(new Bridge(), "LumeMusic");
        web.setWebViewClient(new WebViewClient() {
            @Override public boolean shouldOverrideUrlLoading(WebView v, String url) {
                return !PAGE.equals(url);
            }
            @Override public void onReceivedError(WebView v, int code, String msg, String url) {
                if (PAGE.equals(url)) failure("WebViewError " + code + " • " + msg);
            }
            @Override public void onPageFinished(WebView v, String url) {
                if (v == web && PAGE.equals(url) && ready) setPageVisible(visible);
            }
        });
        web.setWebChromeClient(
                new WebChromeClient() {
                    @Override public boolean onConsoleMessage(ConsoleMessage msg) {
                        // WebView 37 pode passar apenas "Script error" a window.onerror.
                        String file = msg.sourceId(), text = msg.message();
                        if (msg.messageLevel() == ConsoleMessage.MessageLevel.ERROR
                                && file != null && file.startsWith("file:///android_asset/lume-musica/")
                                && file.endsWith(".js") && text != null
                                && (text.contains("Uncaught") || text.contains("Error:"))) {
                            failure(text + " (linha " + msg.lineNumber() + ")");
                            return true;
                        }
                        return super.onConsoleMessage(msg);
                    }

                    @Override
                    public boolean onShowFileChooser(
                            WebView v,
                            ValueCallback<Uri[]> cb,
                            FileChooserParams params) {
                        if (fileCallback != null) fileCallback.onReceiveValue(null);
                        fileCallback = cb;
                        try {
                            Intent i = new Intent(Intent.ACTION_GET_CONTENT);
                            i.setType("audio/*");
                            i.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
                            i.addCategory(Intent.CATEGORY_OPENABLE);
                            host.startActivityForResult(
                                    Intent.createChooser(i, "Adicionar músicas"), 77);
                            return true;
                        } catch (Throwable e) {
                            fileCallback = null;
                            host.show("Seletor de músicas • " + Safe.describe(e));
                            return false;
                        }
                    }
                });
        web.setVisibility(View.GONE);
        root.addView(web, 1, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        ui.postDelayed(watchdog, 20000);
        web.loadUrl(PAGE);
        initialized = true;
    }

    private void evaluate(String js) {
        if (ready) evaluateData(js);
    }

    private void evaluateData(String js) {
        if (web == null || destroyed) return;
        try { web.evaluateJavascript(js, null); }
        catch (Throwable e) {
            Safe.log(host, "music-js", e);
            if (visible) failure(Safe.describe(e));
            else host.show("Lume Música • " + Safe.describe(e));
        }
    }

    private void setPageVisible(boolean on) {
        evaluate("LumeVisible(" + on + ")");
    }

    void show() {
        if (visible || destroyed || host.view == null) return;
        try {
            ensureWeb();
            if (retryInit && !ready) {
                retryInit = false;
                ui.removeCallbacks(watchdog);
                ui.postDelayed(watchdog, 20000);
                web.reload();
            }
            visible = true;
            host.view.pause();
            host.view.setVisibility(View.INVISIBLE);
            web.setVisibility(View.VISIBLE);
            web.setFocusableInTouchMode(true);
            web.setFocusable(true);
            web.requestFocus();
            setPageVisible(true);
        } catch (Throwable e) {
            Safe.log(host, "music-show", e);
            if (!initialized && web != null) {
                root.removeView(web);
                web.destroy();
                web = null;
            }
            if (visible) hide();
            host.show("Lume Música • " + Safe.describe(e));
        }
    }

    void openPlayer() { show(); command("open"); }

    void foreground(boolean on) {
        if (!visible || web == null) return;
        if (on) web.requestFocus();
        setPageVisible(on);
    }

    void hide() {
        if (!visible) return;
        visible = false;
        pendingKey = null;
        setPageVisible(false);
        if (web != null) {
            web.clearFocus();
            web.setFocusable(false);
            web.setFocusableInTouchMode(false);
            web.setVisibility(View.GONE);
        }
        if (host.view != null) {
            host.view.setVisibility(View.VISIBLE);
            host.view.homeFromMusic();
            host.view.resume();
        }
    }

    void trim() { covers.evictAll(); }

    void destroy() {
        if (destroyed) return;
        destroyed = true;
        visible = false;
        ++coverVersion;
        ui.removeCallbacksAndMessages(null);
        images.shutdownNow();
        catalog.close();
        trim();
        cover = null;
        try {
            if (fileCallback != null) fileCallback.onReceiveValue(null);
            fileCallback = null;
            if (web != null) {
                root.removeView(web);
                web.removeJavascriptInterface("LumeMusic");
                web.stopLoading();
                web.destroy();
                web = null;
            }
        } catch (Throwable e) { Safe.log(host, "music-destroy", e); }
    }

    boolean nowPlaying() { return everPlayed && !title.isEmpty(); }

    void command(String cmd) {
        if (!ready) { pendingKey = cmd; return; }
        // Apenas nomes fixos dos comandos do controle entram aqui.
        evaluate("LumeCmd('" + cmd + "')");
    }

    void onFileResult(int result, Intent data) {
        if (fileCallback == null) return;
        Uri[] uris = null;
        try {
            if (result == android.app.Activity.RESULT_OK && data != null) {
                if (data.getClipData() != null) {
                    int n = data.getClipData().getItemCount();
                    uris = new Uri[n];
                    for (int i = 0; i < n; i++)
                        uris[i] = data.getClipData().getItemAt(i).getUri();
                } else if (data.getData() != null) {
                    uris = new Uri[] {data.getData()};
                }
            }
        } catch (Throwable e) { host.show(Safe.describe(e));
        }
        fileCallback.onReceiveValue(uris);
        fileCallback = null;
    }

    private void loadCover(final String path) {
        if (path.equals(coverPath) || destroyed) return;
        final int version = ++coverVersion;
        coverPath = path;
        cover = covers.get(path);
        images.getQueue().clear();
        if (cover != null || path.isEmpty()) return;
        boolean local = path.startsWith("media/") && !path.contains("..") && path.endsWith(".webp");
        if (!local && !path.startsWith("https://")) return;
        images.execute(() -> {
            if (version != coverVersion) return;
            HttpURLConnection conn = null;
            try {
                InputStream source;
                if (local) source = host.getAssets().open("lume-musica/" + path);
                else {
                    conn = (HttpURLConnection) new URL(path).openConnection();
                    conn.setReadTimeout(4500);
                    conn.setConnectTimeout(4500);
                    if (conn.getContentLength() > 1024 * 1024) return;
                    source = conn.getInputStream();
                }
                byte[] bytes;
                try (InputStream in = source; ByteArrayOutputStream out = new ByteArrayOutputStream(32768)) {
                    byte[] buf = new byte[8192];
                    int count;
                    while ((count = in.read(buf)) != -1) {
                        if (version != coverVersion || out.size() + count > 1024 * 1024) return;
                        out.write(buf, 0, count);
                    }
                    bytes = out.toByteArray();
                }
                if (version != coverVersion) return;
                BitmapFactory.Options o = new BitmapFactory.Options();
                o.inJustDecodeBounds = true;
                BitmapFactory.decodeByteArray(bytes, 0, bytes.length, o);
                int edge = Math.max(o.outWidth, o.outHeight);
                if (edge <= 0 || edge > 8192) return;
                o.inPreferredConfig = Bitmap.Config.RGB_565;
                o.inJustDecodeBounds = false;
                o.inSampleSize = 1;
                while (edge / o.inSampleSize > 384) o.inSampleSize *= 2;
                Bitmap result = BitmapFactory.decodeByteArray(bytes, 0, bytes.length, o);
                if (result != null) ui.post(() -> {
                    if (version != coverVersion || destroyed) return;
                    covers.put(path, result);
                    cover = result;
                    redraw();
                });
            } catch (IOException | RuntimeException e) {
                // O ícone local ocupa o espaço da imagem ausente.
                android.util.Log.w("LumeMusic", "Capa indisponível: " + e.getClass().getSimpleName());
            } finally {
                if (conn != null) conn.disconnect();
            }
        });
    }

    private void redraw() {
        Launcher view = host.view;
        if (!visible && view != null && view.active && view.row == 0
                && view.mode == Launcher.MAIN && !view.centerPanel.sleeping()) {
            if (view.controls.focused && view.controls.option == NowControls.PLAY) view.describeMusic();
            view.invalidate();
        }
    }

    final class Bridge {
        @JavascriptInterface public void lookup(int id, String source, String term) {
            catalog.query(id, source, term);
        }

        @JavascriptInterface public void cancel(int id) { catalog.cancel(id); }

        @JavascriptInterface public void ready() {
            ui.post(() -> {
                if (destroyed) return;
                ui.removeCallbacks(watchdog);
                ready = true;
                setPageVisible(visible);
                if (visible && pendingKey != null) command(pendingKey);
                pendingKey = null;
            });
        }

        @JavascriptInterface public void error(final String message) {
            ui.post(() -> failure(message));
        }

        @JavascriptInterface public void notice(final String message) {
            ui.post(() -> { if (!visible && !destroyed) host.show(message); });
        }

        @JavascriptInterface public void state(final String name, final String artist,
                final String album, final boolean run, final double pos, final double dur,
                final int index, final String art, final String badge, final double crop) {
            ui.post(() -> {
                if (destroyed) return;
                try {
                    boolean metadata = trackIndex != index || playing != run || !title.equals(name);
                    boolean changed = metadata || (int) position != (int) pos
                            || (int) duration != (int) dur;
                    playing = run;
                    if (run) everPlayed = true;
                    position = (float) pos;
                    duration = (float) dur;
                    trackIndex = index;
                    title = name == null ? "" : name;
                    if (metadata) {
                        subtitle = artist == null ? "" : artist;
                        if (album != null && !album.isEmpty() && !album.equals(artist))
                            subtitle += "  ·  " + album;
                        caption = "LUME MÚSICA  ·  " + (playing ? "TOCANDO AGORA" : "EM PAUSA")
                                + (badge == null || badge.isEmpty() ? "" : "   •   " + badge);
                        coverFocus = Math.max(0f, Math.min(1f, (float) crop));
                        loadCover(art == null ? "" : art);
                    }
                    if (changed) redraw();
                } catch (Throwable e) {
                    Safe.log(host, "music-state", e);
                    failure(Safe.describe(e));
                }
            });
        }
    }

    boolean mediaKey(KeyEvent event) {
        String cmd;
        switch (event.getKeyCode()) {
            case KeyEvent.KEYCODE_MEDIA_PLAY_PAUSE: cmd = "toggle"; break;
            case KeyEvent.KEYCODE_MEDIA_PLAY: cmd = "play"; break;
            case KeyEvent.KEYCODE_MEDIA_PAUSE: cmd = "pause"; break;
            case KeyEvent.KEYCODE_MEDIA_NEXT: cmd = "next"; break;
            case KeyEvent.KEYCODE_MEDIA_PREVIOUS: cmd = "prev"; break;
            default: return false;
        }
        if (event.getAction() == KeyEvent.ACTION_DOWN && event.getRepeatCount() == 0) command(cmd);
        return true;
    }

    boolean key(KeyEvent e) {
        if (!visible) return false;
        if (mediaKey(e)) return true;
        int code = e.getKeyCode();
        boolean down = e.getAction() == KeyEvent.ACTION_DOWN;
        String action;
        switch (code) {
            case KeyEvent.KEYCODE_BACK:
            case KeyEvent.KEYCODE_BUTTON_B:
            case KeyEvent.KEYCODE_ESCAPE:
                if (e.getAction() == KeyEvent.ACTION_UP && !e.isCanceled()) hide();
                return true;
            case KeyEvent.KEYCODE_VOLUME_UP:
            case KeyEvent.KEYCODE_VOLUME_DOWN:
            case KeyEvent.KEYCODE_VOLUME_MUTE:
                if (code == KeyEvent.KEYCODE_VOLUME_MUTE && e.getRepeatCount() > 0) return true;
                return !down || host.view.volumeKey(code);
            case KeyEvent.KEYCODE_MENU:
                if (down && e.getRepeatCount() == 0) {
                    hide();
                    host.view.panel(Launcher.CONTROLS);
                }
                return true;
            case KeyEvent.KEYCODE_DPAD_LEFT: action = "Left"; break;
            case KeyEvent.KEYCODE_DPAD_RIGHT: action = "Right"; break;
            case KeyEvent.KEYCODE_DPAD_UP: action = "Up"; break;
            case KeyEvent.KEYCODE_DPAD_DOWN: action = "Down"; break;
            case KeyEvent.KEYCODE_DPAD_CENTER:
            case KeyEvent.KEYCODE_BUTTON_A:
            case KeyEvent.KEYCODE_NUMPAD_ENTER:
            case KeyEvent.KEYCODE_ENTER:
                if (e.getRepeatCount() > 0) return true;
                action = "OK";
                break;
            default: return false;
        }
        if (down) command(action);
        return true;
    }
}
