package br.lume.tv;

import android.animation.ValueAnimator;
import android.annotation.TargetApi;
import android.app.NotificationManager;
import android.content.*;
import android.content.pm.PackageManager;
import android.net.*;
import android.os.Build;

// A entrada de cada rotina é segura desde a API 21. Só carregue a implementação
// nova depois de consultar SDK_INT (inclusive nos firmwares de TV antigos).
final class SdkCalls {
    private SdkCalls() {}

    static boolean animations() {
        if (Build.VERSION.SDK_INT < 26) return true;
        try { return Oreo.animations(); }
        catch (LinkageError e) { return true; }
    }

    static boolean needsInstallPermission(PackageManager pm) {
        return Build.VERSION.SDK_INT >= 26 && !Oreo.canInstall(pm);
    }

    static void listen(Context ctx, BroadcastReceiver receiver, IntentFilter filter) {
        if (Build.VERSION.SDK_INT >= 33) Tiramisu.listen(ctx, receiver, filter);
        else ctx.registerReceiver(receiver, filter);
    }

    static boolean quiet(NotificationManager nm) {
        return nm != null && Build.VERSION.SDK_INT >= 23 && Marshmallow.quiet(nm);
    }

    static String network(ConnectivityManager cm) {
        if (Build.VERSION.SDK_INT >= 23) return Marshmallow.network(cm);
        NetworkInfo info = cm.getActiveNetworkInfo();
        if (info == null || !info.isConnected()) return "Sem conexão";
        if (info.getType() == ConnectivityManager.TYPE_WIFI) return "Wi-Fi";
        return info.getType() == ConnectivityManager.TYPE_ETHERNET ? "Cabo" : "Conectada";
    }

    @TargetApi(23)
    private static final class Marshmallow {
        static boolean quiet(NotificationManager nm) {
            int filter = nm.getCurrentInterruptionFilter();
            return filter != NotificationManager.INTERRUPTION_FILTER_ALL
                    && filter != NotificationManager.INTERRUPTION_FILTER_UNKNOWN;
        }
        static String network(ConnectivityManager cm) {
            NetworkCapabilities cap = cm.getNetworkCapabilities(cm.getActiveNetwork());
            if (cap == null) return "Sem conexão";
            if (cap.hasTransport(NetworkCapabilities.TRANSPORT_WIFI)) return "Wi-Fi";
            if (cap.hasTransport(NetworkCapabilities.TRANSPORT_ETHERNET)) return "Cabo";
            return "Conectada";
        }
    }

    @TargetApi(26)
    private static final class Oreo {
        static boolean animations() { return ValueAnimator.areAnimatorsEnabled(); }
        static boolean canInstall(PackageManager pm) { return pm.canRequestPackageInstalls(); }
    }

    @TargetApi(33)
    private static final class Tiramisu {
        static void listen(Context ctx, BroadcastReceiver receiver, IntentFilter filter) {
            ctx.registerReceiver(receiver, filter, Context.RECEIVER_EXPORTED);
        }
    }
}
