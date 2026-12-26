package br.lume.tv;

import android.net.Uri;
import android.os.Handler;
import android.os.Looper;
import org.json.JSONArray;
import org.json.JSONObject;
import java.io.*;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.concurrent.*;

/** Somente metadados. O WebView local não precisa de acesso universal a arquivos ou à rede. */
final class MusicCatalog {
    interface Reply {
        void accept(int id, String json, String error);
    }

    private final Reply reply;
    private final Handler main = new Handler(Looper.getMainLooper());
    private final ThreadPoolExecutor pool = new ThreadPoolExecutor(2, 2, 15, TimeUnit.SECONDS,
            new ArrayBlockingQueue<Runnable>(4));
    private final ConcurrentHashMap<Integer, Job> jobs = new ConcurrentHashMap<>();
    private volatile boolean closed;

    MusicCatalog(Reply reply) {
        this.reply = reply;
        pool.allowCoreThreadTimeOut(true);
    }

    void close() {
        closed = true;
        jobs.clear();
        pool.shutdownNow();
        main.removeCallbacksAndMessages(null);
    }

    void cancel(int id) {
        Job job = jobs.remove(id);
        if (job != null) pool.remove(job);
    }

    void query(int id, String source, String term) {
        if (closed || term == null || term.length() > 80) return;
        String api = "https://api.audius.co/v1/tracks/";
        String url;
        if ("home".equals(source)) url = api + "trending?app_name=LumeTV&limit=32";
        else if ("audius".equals(source))
            url = api + "search?query=" + Uri.encode(term) + "&app_name=LumeTV&limit=16";
        else if ("itunes".equals(source))
            url = "https://itunes.apple.com/search?term=" + Uri.encode(term)
                    + "&media=music&entity=song&limit=12&country=BR";
        else return;
        Job job = new Job(id, url, "itunes".equals(source));
        jobs.put(id, job);
        try { pool.execute(job); }
        catch (RejectedExecutionException e) { job.finish(null, "Fila ocupada"); }
    }

    // Descarta biografias, perfis e demais campos antes de enviar o JSON à UI.
    static String compact(String source, boolean apple) throws Exception {
        String key = apple ? "results" : "data";
        JSONArray rows = new JSONObject(source).getJSONArray(key);
        JSONArray list = new JSONArray();
        for (int i = 0; i < Math.min(32, rows.length()); i++) {
            JSONObject track = rows.optJSONObject(i);
            if (track == null) continue;
            if (apple) {
                list.put(new JSONObject(track, new String[]{"trackId","trackName","artistName",
                        "primaryGenreName","previewUrl","artworkUrl100","collectionName"}));
            } else {
                JSONObject item = new JSONObject(track, new String[]{"id","title","genre","duration",
                        "is_streamable","is_stream_gated","is_unlisted"});
                JSONObject art = track.optJSONObject("artwork");
                if (art != null)
                    item.put("artwork", new JSONObject(art, new String[]{"150x150","480x480"}));
                JSONObject user = track.optJSONObject("user");
                if (user != null) item.put("user", new JSONObject(user, new String[]{"name"}));
                list.put(item);
            }
        }
        return new JSONObject().put(key, list).toString();
    }

    private final class Job implements Runnable {
        final int id;
        final String endpoint;
        final boolean apple;

        Job(int id, String url, boolean apple) {
            this.id = id;
            this.endpoint = url;
            this.apple = apple;
        }

        boolean active() { return !closed && jobs.get(id) == this; }

        void finish(final String json, final String error) {
            if (!active()) return;
            main.post(() -> {
                if (!closed && jobs.remove(id, this)) reply.accept(id, json, error);
            });
        }

        @Override public void run() {
            if (!active()) return;
            HttpURLConnection connection = null;
            try {
                connection = (HttpURLConnection) new URL(endpoint).openConnection();
                connection.setConnectTimeout(5000);
                connection.setReadTimeout(7000);
                connection.setRequestProperty("Accept", "application/json, text/javascript");
                int code = connection.getResponseCode();
                if (code != 200) { finish(null, "HTTP " + code); return; }
                try (InputStream in = connection.getInputStream();
                     ByteArrayOutputStream data = new ByteArrayOutputStream(32768)) {
                    byte[] buf = new byte[8192];
                    int n;
                    while ((n = in.read(buf)) != -1) {
                        if (!active()) return;
                        if (data.size() + n > 1024 * 1024) throw new IOException("Resposta grande");
                        data.write(buf, 0, n);
                    }
                    if (active()) finish(compact(data.toString("UTF-8"), apple), "");
                }
            } catch (Exception e) { finish(null, e.getClass().getSimpleName()); }
            finally { if (connection != null) connection.disconnect(); }
        }
    }
}
