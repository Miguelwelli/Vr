package br.lume.tv;

import android.service.notification.NotificationListenerService;

/**
 * Serviço sem interface.
 *
 * <p>O Android só entrega {@code MediaSessionManager.getActiveSessions()} a um app que tenha um
 * listener de notificações habilitado. Este serviço é esse componente: ele não mostra nada, não
 * lê o texto das notificações e não guarda dado nenhum. O launcher usa apenas as sessões de mídia,
 * através de {@link NowPlaying}.
 *
 * <p>O usuário habilita em Configurações → Acesso a notificações → Lume TV, e o launcher pede isso
 * na primeira execução.
 */
public final class MediaService extends NotificationListenerService {
    private static final String TAG = "LumeTV";

    @Override
    public void onListenerConnected() {
        try {
            android.util.Log.i(TAG, "Acesso a notificações conectado: sessões de mídia liberadas");
        } catch (Throwable ignored) {
            // Um firmware sem Log não pode derrubar o serviço.
        }
    }

    @Override
    public void onListenerDisconnected() {
        try {
            android.util.Log.i(TAG, "Acesso a notificações desconectado: \"Tocando agora\" escondido");
        } catch (Throwable ignored) {
        }
    }
}
