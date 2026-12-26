package br.lume.tv;

import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.os.Process;

import java.io.File;
import java.io.FileWriter;
import java.util.Map;

// Blindagem: nenhuma leitura de preferência, thread ou callback pode fechar o
// launcher. Erro vira log em arquivo + tela de erro fotografável.
final class Safe {
    private Safe() {}

    // ---- Preferências com checagem de tipo (dados de versões antigas) ----
    static int getInt(SharedPreferences p, String key, int def, int min, int max) {
        try {
            Object v = p.getAll().get(key);
            int n = v instanceof Number ? ((Number) v).intValue() : def;
            return Math.max(min, Math.min(max, n));
        } catch (Throwable ignored) {
            return def;
        }
    }

    static boolean getBoolean(SharedPreferences p, String key, boolean def) {
        try {
            Object v = p.getAll().get(key);
            return v instanceof Boolean ? (Boolean) v : def;
        } catch (Throwable ignored) {
            return def;
        }
    }

    static String getString(SharedPreferences p, String key, String def) {
        try {
            Object v = p.getAll().get(key);
            return v instanceof String ? (String) v : def;
        } catch (Throwable ignored) {
            return def;
        }
    }

    // ---- Log simples em arquivo interno (files/lume-erro.txt) ----
    static synchronized void log(Context ctx, String where, Throwable e) {
        try {
            File f = new File(ctx.getFilesDir(), "lume-erro.txt");
            if (f.length() > 65536) f.delete();
            FileWriter w = new FileWriter(f, true);
            w.write(System.currentTimeMillis() + " " + where + " "
                    + e.getClass().getName() + ": " + String.valueOf(e.getMessage()) + "\n");
            StackTraceElement[] st = e.getStackTrace();
            for (int i = 0; i < Math.min(6, st.length); i++) w.write("  at " + st[i] + "\n");
            w.close();
        } catch (Throwable ignored) {
        }
    }

    static String describe(Throwable e) {
        String msg = e.getMessage();
        return e.getClass().getSimpleName() + (msg == null || msg.isEmpty() ? "" : "\n" + msg);
    }

    // ---- Handler global: qualquer thread que crashar abre a tela de erro ----
    private static volatile boolean handling;

    static void installHandler(final Context ctx) {
        final Context app = ctx.getApplicationContext();
        final Thread.UncaughtExceptionHandler previous =
                Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler(
                (thread, e) -> {
                    if (handling) {
                        Process.killProcess(Process.myPid());
                        return;
                    }
                    handling = true;
                    log(app, "uncaught:" + thread.getName(), e);
                    try {
                        Intent i = new Intent(app, ErrorActivity.class);
                        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK
                                | Intent.FLAG_ACTIVITY_CLEAR_TASK);
                        i.putExtra("erro", describe(e));
                        i.putExtra("onde", thread.getName());
                        app.startActivity(i);
                    } catch (Throwable ignored) {
                        if (previous != null) previous.uncaughtException(thread, e);
                    }
                    // Dá um instante para a tela de erro (outro processo) subir.
                    try {
                        Thread.sleep(350);
                    } catch (Throwable ignored) {
                    }
                    Process.killProcess(Process.myPid());
                });
    }
}
