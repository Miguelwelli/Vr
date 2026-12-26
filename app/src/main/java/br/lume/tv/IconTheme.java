package br.lume.tv;

// Base artwork is 306 x 186. Size each glyph by optical weight, in that coordinate space.
enum IconTheme {
    HOME(R.drawable.mark, 104, 0xff2c3c5e, 0xff111c32, 0xff050913),
    RECENT(R.drawable.recent, 132, 0xffff7d8e, 0xffff3c62, 0xfffe1c55),
    FLOWER(R.drawable.colors, 145, 0xffffffff, 0xfffcfdff, 0xfff5f9ff),
    SEARCH(R.drawable.find, 132, 0xff75ffb3, 0xff16df83, 0xff00be65),
    CLOCK(R.drawable.clock, 134, 0xffff9bdd, 0xffff50b2, 0xfffb3099),
    RINGS(R.drawable.control, 136, 0xff31416a, 0xff1b2344, 0xff0c1023),
    GAMES(R.drawable.tile_arcade, 137, 0xffff7e9d, 0xffff416a, 0xffff234f),
    MUSIC(R.drawable.tile_music, 132, 0xffff96db, 0xffff53b9, 0xfff82d97),
    VIDEO(R.drawable.tile_video, 144, 0xff73fda9, 0xff21e479, 0xff0ac85b),
    CAMERA(R.drawable.tile_photo, 138, 0xff8794ad, 0xff515b72, 0xff333d51),
    SETTINGS(R.drawable.tile_settings, 142, 0xffe9edf6, 0xffbfc7d6, 0xff9099ae),
    FILES(R.drawable.tile_files, 147, 0xff7cdfff, 0xff2695fa, 0xff0169ee),
    MAIL(R.drawable.tile_mail, 135, 0xff5acdfa, 0xff2996fd, 0xff1461fc),
    CHAT(R.drawable.tile_chat, 138, 0xff8af883, 0xff42e254, 0xff0fcb4a),
    CONTACTS(R.drawable.tile_people, 135, 0xffb1acff, 0xff7473ee, 0xff5d50dc),
    BROWSER(R.drawable.tile_browser, 147, 0xfffcfeff, 0xfff6fbff, 0xffe4f1ff),
    PODCASTS(R.drawable.tile_podcast, 133, 0xffe484ff, 0xffb33afa, 0xff8724da),
    CALCULATOR(R.drawable.tile_calc, 137, 0xff505361, 0xff252734, 0xff10121c),
    PHONE(R.drawable.tile_phone, 132, 0xff7df795, 0xff28de64, 0xff09bd47),
    CALENDAR(R.drawable.tile_calendar, 138, 0xffffa68a, 0xffff614a, 0xfffb362e),
    TIME(R.drawable.tile_time, 140, 0xff272b37, 0xff101118, 0xff030407),
    MOVIES(R.drawable.tile_movies, 145, 0xffffc758, 0xffff8c12, 0xffff6615),
    YOUTUBE(R.drawable.tile_youtube, 146, 0xffffffff, 0xfffdfdff, 0xfff3f6fc),
    STORE(R.drawable.tile_store, 133, 0xff64b5ff, 0xff2c7be5, 0xff1550b8);
    final int glyph, height;
    final int[] colors;

    IconTheme(int glyph, int height, int top, int middle, int bottom) {
        this.glyph = glyph;
        this.height = height;
        colors = new int[] {top, middle, bottom};
    }

    // Same order as Catalog's built-in shortcuts. Pins and launch intents never depend on the art.
    private static final IconTheme[] BUILT_INS = {HOME, RECENT, FLOWER, SEARCH, CLOCK, RINGS, STORE, MUSIC};

    static IconTheme forItem(Catalog.Item item) {
        if (item.type >= 0) return BUILT_INS[item.type];
        switch (item.info.activityInfo.packageName) {
            case "com.google.android.play.games":
                return GAMES;
            case "com.android.music":
            case "com.apple.android.music":
            case "com.google.android.music":
                return MUSIC;
            case "com.google.android.apps.tachyon":
            case "com.google.android.apps.meetings":
            case "com.google.android.apps.meet":
                return VIDEO;
            case "com.android.gallery":
            case "com.android.gallery3d":
            case "com.google.android.apps.photos":
                return FLOWER;
            case "com.android.camera":
            case "com.android.camera2":
            case "com.google.android.GoogleCamera":
                return CAMERA;
            case "com.android.settings":
            case "com.android.tv.settings":
            case "com.google.android.tv.settings":
                return SETTINGS;
            case "com.android.documentsui":
            case "com.google.android.documentsui":
            case "com.google.android.apps.nbu.files":
            case "com.android.fileexplorer":
                return FILES;
            case "com.android.email":
                return MAIL;
            case "com.android.mms":
            case "com.android.messaging":
            case "com.google.android.apps.messaging":
                return CHAT;
            case "com.android.contacts":
            case "com.google.android.contacts":
                return CONTACTS;
            case "com.android.browser":
                return BROWSER;
            case "com.google.android.apps.podcasts":
                return PODCASTS;
            case "com.android.calculator2":
            case "com.google.android.calculator":
                return CALCULATOR;
            case "com.android.dialer":
            case "com.google.android.dialer":
                return PHONE;
            case "com.android.calendar":
            case "com.google.android.calendar":
                return CALENDAR;
            case "com.android.deskclock":
            case "com.google.android.deskclock":
                return TIME;
            case "com.google.android.videos":
            case "com.android.videoplayer":
                return MOVIES;
            case "com.google.android.youtube.tv":
            case "com.google.android.youtube":
                return YOUTUBE;
            case "com.android.vending":
                return STORE;
            default:
                return null;
        }
    }
}
