package br.lume.tv;

import android.content.*;
import android.content.pm.*;

import java.text.Collator;
import java.text.Normalizer;
import java.util.*;

final class Catalog {
    static final int APP = -1, ALL = 0, HISTORY = 1, WALL = 2, SEARCH = 3, CLOCK = 4, PANEL = 5, STORE = 6, MUSIC = 7;
    static final String[] NAMES = {
        "Todos os apps", "Recentes", "Papéis de parede", "Buscar", "Relógio", "Central de controle", "Lume Store", "Lume Música"
    };
    static final int[] SKIES = {R.drawable.sky0, R.drawable.sky1, R.drawable.sky2, R.drawable.sky3};
    static final String[] SKYNAMES = {"Azul profundo", "Aurora", "Pôr do sol", "Grafite"};
    static final String[] PRIORITY = {
        "com.google.android.youtube.tv",
        "com.google.android.youtube",
        "com.netflix.ninja",
        "com.netflix.mediaclient",
        "com.amazon.amazonvideo.livingroom",
        "com.amazon.avod.thirdpartyclient",
        "com.disney.disneyplus",
        "com.globo.globotv",
        "com.spotify.tv.android",
        "com.spotify.music",
        "com.wbd.stream",
        "com.android.vending",
        "org.videolan.vlc",
        "org.xbmc.kodi",
        "com.google.android.apps.photos"
    };

    static final class Item {
        final String id, name, query;
        final int type;
        final ResolveInfo info;
        final boolean tv;

        Item(int t) {
            type = t;
            id = "@" + t;
            name = NAMES[t];
            info = null;
            tv = false;
            query = clean(name);
        }

        Item(ResolveInfo r, String n, boolean tv) {
            type = APP;
            info = r;
            this.tv = tv;
            name = n;
            query = clean(name);
            id =
                    new ComponentName(r.activityInfo.packageName, r.activityInfo.name)
                            .flattenToString();
        }

        Intent launch() {
            return new Intent(Intent.ACTION_MAIN)
                    .addCategory(tv ? Intent.CATEGORY_LEANBACK_LAUNCHER : Intent.CATEGORY_LAUNCHER)
                    .setComponent(ComponentName.unflattenFromString(id))
                    .addFlags(
                            Intent.FLAG_ACTIVITY_NEW_TASK
                                    | Intent.FLAG_ACTIVITY_RESET_TASK_IF_NEEDED);
        }
    }

    static String clean(String s) {
        if (s == null) s = "";
        return Normalizer.normalize(s, Normalizer.Form.NFD)
                .replaceAll("\\p{M}+", "")
                .toUpperCase(Locale.ROOT);
    }

    final Item[] builtins = new Item[8], dock = new Item[6];
    final ArrayList<Item> grid = new ArrayList<>(), recent = new ArrayList<>();
    final HashMap<String, Item> lookup = new HashMap<>();
    final SharedPreferences prefs;

    Catalog(SharedPreferences p) {
        prefs = p;
        for (int i = 0; i < 8; i++) {
            builtins[i] = new Item(i);
            if (i < dock.length) dock[i] = builtins[i];
            lookup.put(builtins[i].id, builtins[i]);
        }
        for (int i = 1; i < 8; i++) grid.add(builtins[i]);
    }

    // Read package metadata on the worker thread. Choose leanback if a package has both entries.
    static List<Item> scan(Context ctx) {
        PackageManager pm = ctx.getPackageManager();
        ArrayList<Item> items = new ArrayList<>();
        HashSet<String> tvPackages = new HashSet<>(), seen = new HashSet<>();
        for (boolean tv : new boolean[] {true, false}) {
            Intent filter =
                    new Intent(Intent.ACTION_MAIN)
                            .addCategory(
                                    tv
                                            ? Intent.CATEGORY_LEANBACK_LAUNCHER
                                            : Intent.CATEGORY_LAUNCHER);
            List<ResolveInfo> entries;
            try {
                entries = pm.queryIntentActivities(filter, 0);
            } catch (Throwable ignored) {
                continue;
            }
            if (entries == null) continue;
            for (ResolveInfo r : entries) {
              try {
                if (r == null) continue;
                ActivityInfo a = r.activityInfo;
                if (a == null
                        || !a.enabled
                        || !a.exported
                        || ctx.getPackageName().equals(a.packageName)
                        || (!tv && tvPackages.contains(a.packageName))) continue;
                if (a.permission != null
                        && pm.checkPermission(a.permission, ctx.getPackageName())
                                != PackageManager.PERMISSION_GRANTED) continue;
                String name = a.packageName;
                try {
                    CharSequence label = r.loadLabel(pm);
                    if (label != null && label.length() > 0)
                        name = label.toString().replace('\n', ' ').trim();
                } catch (RuntimeException ignored) {
                }
                Item item = new Item(r, name, tv);
                if (seen.add(item.id)) items.add(item);
                if (tv) tvPackages.add(a.packageName);
              } catch (Throwable ignored) {
              }
            }
        }
        final Collator sort = Collator.getInstance(new Locale("pt", "BR"));
        Collections.sort(items, (a, b) -> sort.compare(a.name, b.name));
        return items;
    }

    void replace(List<Item> items) {
        grid.clear();
        lookup.clear();
        for (Item it : builtins) lookup.put(it.id, it);
        if (items != null)
            for (Item it : items) {
                if (it == null || it.id == null) continue;
                grid.add(it);
                lookup.put(it.id, it);
            }
        for (int i = 1; i < 8; i++) grid.add(builtins[i]);
        ArrayList<Item> defaults = new ArrayList<>();
        for (String key : PRIORITY)
            if (items != null)
              for (Item it : items)
                if (it != null && it.info != null && it.info.activityInfo != null
                        && key.equals(it.info.activityInfo.packageName)) {
                    defaults.add(it);
                    break;
                }

        HashSet<Item> pinned = new HashSet<>();
        for (int i = 1; i <= 5; i++) {
            Item pin = lookup.get(Safe.getString(prefs, "slot" + i, ""));
            dock[i] = (pin != null && pin.type != ALL && pinned.add(pin)) ? pin : null;
        }
        for (int i = 1; i <= 5; i++) {
            if (dock[i] != null) continue;
            if (i < 5)
                for (Item it : defaults)
                    if (pinned.add(it)) {
                        dock[i] = it;
                        break;
                    }
            if (dock[i] == null && pinned.add(builtins[i])) dock[i] = builtins[i];
            if (dock[i] == null)
                for (int k = 1; k <= 5; k++)
                    if (pinned.add(builtins[k])) {
                        dock[i] = builtins[k];
                        break;
                    }
        }
        for (int i = 0; i < dock.length; i++) if (dock[i] == null) dock[i] = builtins[i];
        boolean hasMusic = false;
        for (Item it : dock) if (it != null && it.type == MUSIC) hasMusic = true;
        if (!hasMusic && Safe.getString(prefs, "slot5", "").isEmpty()) dock[5] = builtins[MUSIC];
        recent.clear();
        for (String key : Safe.getString(prefs, "recent", "").split("\\|")) {
            Item entry = lookup.get(key);
            if (entry != null && entry.type == APP && !recent.contains(entry)
                    && recent.size() < 6) recent.add(entry);
        }
    }

    void record(Item app) {
        recent.remove(app);
        recent.add(0, app);
        while (recent.size() > 6) recent.remove(recent.size() - 1);
        StringBuilder ids = new StringBuilder();
        for (Item it : recent) ids.append(it.id).append('|');
        prefs.edit().putString("recent", ids.toString()).apply();
    }

    void pin(Item item, int slot) {
        if (slot < 1 || slot > 5 || item == null || item.type == ALL) return;
        for (int i = 1; i <= 5; i++)
            if (dock[i] != null && item.id.equals(dock[i].id)) {
                dock[i] = dock[slot];
                break;
            }
        dock[slot] = item;
        SharedPreferences.Editor e = prefs.edit();
        for (int i = 1; i <= 5; i++)
            e.putString("slot" + i, dock[i] == null ? builtins[i].id : dock[i].id);
        e.apply();
    }
}
