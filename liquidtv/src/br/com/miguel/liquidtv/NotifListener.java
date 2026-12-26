package br.com.miguel.liquidtv;

import android.service.notification.NotificationListenerService;

/**
 * Declared so the launcher can mirror the real media session
 * (Spotify / YouTube Music) when the user grants notification access
 * in Android settings. Purely passive — shows no UI.
 */
public class NotifListener extends NotificationListenerService {
}
