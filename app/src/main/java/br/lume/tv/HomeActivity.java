package br.lume.tv;

import static br.lume.tv.Catalog.*;

import android.app.*;
import android.content.*;
import android.net.*;
import android.os.*;
import android.provider.Settings;
import android.view.*;
import android.widget.FrameLayout;
import android.widget.Toast;

import java.util.*;
import java.util.concurrent.*;

public final class HomeActivity extends Activity {
    private final ExecutorService worker = Executors.newSingleThreadExecutor();
    private final Handler ui = new Handler(Looper.getMainLooper());
    private Catalog data;
    Launcher view;
    Music music;
    VolumePill volume;
    private FrameLayout root;
    private Artwork art;
    private boolean active, dirty = true, mediaAsked;
    private int scanId;
    int profile;
    private final BroadcastReceiver receiver =
            new BroadcastReceiver() {
                public void onReceive(Context c, Intent i) {
                  try {
                    dirty = true;
                    ui.removeCallbacks(reload);
                    if (active) ui.postDelayed(reload, 230);
                  } catch (Throwable ignored) {
                  }
                }
            };
    private final Runnable reload = () -> refresh();

    private void refresh() {
        if (!dirty || !active) return;
        dirty = false;
        final int request = ++scanId;
        try {
            worker.execute(
                    () -> {
                        try {
                            List<Item> list = Catalog.scan(getApplicationContext());
                            ui.post(
                                    () -> {
                                        try {
                                            if (request != scanId || isDestroyed()) return;
                                            if (data != null) data.replace(list);
                                            if (art != null) art.clear();
                                            if (view != null) view.dataChanged();
                                        } catch (Throwable e) {
                                            Safe.log(getApplicationContext(), "refresh-ui", e);
                                            showError(e);
                                        }
                                    });
                        } catch (Throwable e) {
                            Safe.log(getApplicationContext(), "scan", e);
                            ui.post(() -> {
                                if (!isDestroyed()) show("Lista de apps • " + Safe.describe(e));
                            });
                        }
                    });
        } catch (Throwable e) {
            Safe.log(getApplicationContext(), "refresh", e);
            show("Lista de apps • " + Safe.describe(e));
        }
    }

    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        try {
            Safe.installHandler(this);
        } catch (Throwable ignored) {
        }
        try {
            start();
        } catch (Throwable e) {
            Safe.log(getApplicationContext(), "onCreate", e);
            showError(e);
        }
    }

    // Tela de erro dentro do app: nome da exceção em texto grande, nunca fecha.
    void showError(Throwable e) {
        try {
            view = null;
            if (music != null) music.destroy();
            ErrorActivity.display(this, Safe.describe(e), "Inicialização");
        } catch (Throwable ignored) {
        }
    }

    private void start() {
        try {
            getWindow().setBackgroundDrawable(null);
        } catch (Throwable ignored) {
        }
        profile = Safe.getInt(getSharedPreferences("lume", MODE_PRIVATE), "perfil", 0, 0, 1);
        mediaAsked =
                Safe.getBoolean(
                        getSharedPreferences("lume", MODE_PRIVATE), "mediaPedido", false);
        data =
                new Catalog(
                        getSharedPreferences(
                                profile == 1 ? "visitas" : "preferencias", MODE_PRIVATE));
        boolean low = true;
        try {
            ActivityManager am = (ActivityManager) getSystemService(ACTIVITY_SERVICE);
            low = am == null || am.isLowRamDevice() || am.getMemoryClass() <= 96;
        } catch (Throwable ignored) {
        }
        art =
                new Artwork(
                        getApplicationContext(),
                        worker,
                        low,
                        () -> {
                            try {
                                if (view != null) view.artChanged();
                            } catch (Throwable e) {
                                Safe.log(getApplicationContext(), "artChanged", e);
                            }
                        });
        view = new Launcher(this, data, art);
        root = new FrameLayout(this);
        root.addView(view);
        volume = new VolumePill(this);
        root.addView(volume);
        music = new Music(this, root);
        setContentView(root);
        immersive();
        try {
            IntentFilter f = new IntentFilter();
            f.addAction(Intent.ACTION_PACKAGE_ADDED);
            f.addAction(Intent.ACTION_PACKAGE_REMOVED);
            f.addAction(Intent.ACTION_PACKAGE_CHANGED);
            f.addAction(Intent.ACTION_PACKAGE_REPLACED);
            f.addDataScheme("package");
            SdkCalls.listen(this, receiver, f);
        } catch (Throwable e) {
            Safe.log(getApplicationContext(), "registerReceiver", e);
        }
    }

    private void immersive() {
      try {
        getWindow()
                .getDecorView()
                .setSystemUiVisibility(
                        View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                                | View.SYSTEM_UI_FLAG_FULLSCREEN
                                | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                                | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                                | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                                | View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
      } catch (Throwable ignored) {
      }
    }

    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        try {
            if (focus) {
                immersive();
                if (view != null && active) view.centerPanel.refresh();
            }
        } catch (Throwable e) {
            Safe.log(getApplicationContext(), "onWindowFocusChanged", e);
        }
    }

    @Override
    public void onNewIntent(Intent i) {
        super.onNewIntent(i);
        try {
            setIntent(i);
            if (music != null && music.visible) music.hide();
            if (view != null) view.home();
        } catch (Throwable e) {
            Safe.log(getApplicationContext(), "onNewIntent", e);
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        try {
            active = true;
            immersive();
            if (view == null) return;
            refresh();
            if (music != null && music.visible) music.foreground(true);
            else view.resume();
            askMediaAccess();
        } catch (Throwable e) {
            Safe.log(getApplicationContext(), "onResume", e);
            showError(e);
        }
    }

    @Override
    protected void onPause() {
        try {
            active = false;
            if (music != null && music.visible) music.foreground(false);
            if (view != null) view.pause();
        } catch (Throwable e) {
            Safe.log(getApplicationContext(), "onPause", e);
        }
        super.onPause();
    }

    @Override
    protected void onDestroy() {
        try {
            unregisterReceiver(receiver);
        } catch (RuntimeException ignored) {
        }
        if (view != null) view.close();
        if (music != null) music.destroy();
        if (art != null) art.closed = true;
        worker.shutdownNow();
        ui.removeCallbacksAndMessages(null);
        super.onDestroy();
    }

    /**
     * Pedido único de acesso a notificações.
     *
     * <p>Sem esse acesso o Android não entrega as sessões de mídia dos outros apps, e as seções
     * "Tocando agora" e "Continuar assistindo" simplesmente não aparecem. Nada é pedido de novo
     * depois da primeira resposta.
     */
    private void askMediaAccess() {
        if (mediaAsked) return;
        try {
            if (NowPlaying.granted(this)) return;
            mediaAsked = true;
            getSharedPreferences("lume", MODE_PRIVATE)
                    .edit()
                    .putBoolean("mediaPedido", true)
                    .apply();
            new AlertDialog.Builder(this)
                    .setTitle("Tocando agora")
                    .setMessage(
                            "O Lume lê as sessões de mídia do Android para mostrar o que está"
                                + " tocando e o que ficou pela metade. O acesso é opcional; sem ele"
                                + " essas duas seções ficam escondidas.\n\nEm Configurações →"
                                + " Acesso a notificações, marque Lume TV.")
                    .setPositiveButton("Abrir ajustes", (dialog, which) -> NowPlaying.request(this))
                    .setNegativeButton("Agora não", null)
                    .show();
        } catch (Throwable e) {
            Safe.log(getApplicationContext(), "askMediaAccess", e);
        }
    }

    @Override
    public void onTrimMemory(int level) {
        super.onTrimMemory(level);
        try {
            if (music != null) music.trim();
            if (view != null && art != null
                    && (!active || level >= TRIM_MEMORY_RUNNING_CRITICAL)) art.trim(view.theme);
        } catch (Throwable e) {
            Safe.log(getApplicationContext(), "onTrimMemory", e);
        }
    }

    @Override
    public void onBackPressed() {
        try {
            if (music != null && music.visible) { music.hide(); return; }
            if ((view == null || !view.back()) && !isPrimaryHome()) finish();
        } catch (Throwable e) {
            Safe.log(getApplicationContext(), "onBackPressed", e);
        }
    }

    boolean isPrimaryHome() {
      try {
        Intent i = getIntent();
        if (i != null && i.hasCategory(Intent.CATEGORY_HOME)) return true;
        Intent home = new Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_HOME);
        android.content.pm.ResolveInfo r =
                getPackageManager()
                        .resolveActivity(
                                home, android.content.pm.PackageManager.MATCH_DEFAULT_ONLY);
        return r != null
                && r.activityInfo != null
                && getPackageName().equals(r.activityInfo.packageName);
      } catch (Throwable e) {
        return true; // na dúvida, não fecha o launcher
      }
    }

    @Override
    public boolean dispatchKeyEvent(KeyEvent e) {
        try {
            if (music != null && music.visible) {
                if (music.key(e)) return true;
                return super.dispatchKeyEvent(e);
            }
            if (view != null && view.key(e)) return true;
        } catch (Throwable err) {
            Safe.log(getApplicationContext(), "dispatchKeyEvent", err);
            show("Controle • " + Safe.describe(err));
            return true;
        }
        return super.dispatchKeyEvent(e);
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request == 77 && music != null) music.onFileResult(result, data);
    }

    void open(Item item, int x, int y, int w, int h) {
        try {
            ActivityOptions options =
                    ActivityOptions.makeScaleUpAnimation(
                            view, x, y, Math.max(1, w), Math.max(1, h));
            startActivity(item.launch(), options.toBundle());
            data.record(item);
        } catch (Throwable e) {
            Safe.log(getApplicationContext(), "open", e);
            show("Não foi possível abrir " + item.name);
            dirty = true;
            refresh();
        }
    }

    void show(String text) {
        try {
            Toast.makeText(this, text, Toast.LENGTH_SHORT).show();
        } catch (Throwable ignored) {
        }
    }

    void switchProfile(int index) {
        if (index == profile || (index != 0 && index != 1)) return;
        getSharedPreferences("lume", MODE_PRIVATE).edit().putInt("perfil", index).apply();
        recreate();
    }

    void system(String... actions) {
        for (String key : actions) {
            try {
                startActivity(new Intent(key));
                return;
            } catch (ActivityNotFoundException | SecurityException ignored) {
                // Some TV builds only expose the main settings activity.
            }
        }
        show("Abra esta opção nos ajustes da TV Box.");
        settings(2);
    }

    void settings(int action) {
        String[] options =
                action == 0
                        ? new String[] {
                            Settings.ACTION_WIFI_SETTINGS,
                            Settings.ACTION_WIRELESS_SETTINGS,
                            Settings.ACTION_SETTINGS
                        }
                        : action == 1
                                ? new String[] {
                                    "android.settings.HOME_SETTINGS",
                                    "android.settings.MANAGE_DEFAULT_APPS_SETTINGS"
                                }
                                : new String[] {Settings.ACTION_SETTINGS};
        for (String key : options)
            try {
                startActivity(new Intent(key));
                return;
            } catch (RuntimeException ignored) {
            }
        show(
                action == 1
                        ? "Esta TV Box não oferece um seletor de tela inicial."
                        : "Ajuste indisponível nesta TV Box.");
    }

    String network() {
        try {
            ConnectivityManager cm = (ConnectivityManager) getSystemService(CONNECTIVITY_SERVICE);
            if (cm == null) return "Ajustes";
            return SdkCalls.network(cm);
        } catch (Throwable e) {
            return "Ajustes";
        }
    }
}
