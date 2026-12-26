package br.lume.tv;

import android.app.Activity;
import android.os.Build;
import android.os.Bundle;
import android.util.TypedValue;
import android.view.Gravity;
import android.widget.ScrollView;
import android.widget.TextView;

// Em processo separado para que a exceção continue visível após uma falha fatal.
public final class ErrorActivity extends Activity {
    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        String erro = getIntent() == null ? null : getIntent().getStringExtra("erro");
        String onde = getIntent() == null ? null : getIntent().getStringExtra("onde");
        display(this, erro, onde);
    }

    static void display(Activity host, String error, String where) {
        int h = host.getResources().getDisplayMetrics().heightPixels;
        ScrollView scroll = new ScrollView(host);
        scroll.setFillViewport(true);
        scroll.setBackgroundColor(0xff12265c);
        TextView text = new TextView(host);
        text.setText("Lume TV  •  Android API " + Build.VERSION.SDK_INT
                + (where == null ? "" : "  •  " + where)
                + "\n\n" + (error == null ? "Erro desconhecido" : error)
                + "\n\nFotografe esta tela. Use as setas para ler a mensagem completa.");
        text.setTextColor(0xffffffff);
        text.setTextSize(TypedValue.COMPLEX_UNIT_PX, Math.max(16f,h / 28f));
        text.setGravity(Gravity.CENTER);
        text.setPadding(h / 10, h / 14, h / 10, h / 14);
        scroll.addView(text);
        host.setContentView(scroll);
        scroll.requestFocus();
    }
}
