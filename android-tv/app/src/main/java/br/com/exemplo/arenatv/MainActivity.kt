package br.com.exemplo.arenatv

import android.app.Activity
import android.app.AlertDialog
import android.content.Context
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.KeyEvent
import android.view.View
import android.view.WindowManager
import android.webkit.WebResourceError
import android.webkit.WebResourceRequest
import android.webkit.WebView
import android.webkit.WebViewClient
import android.widget.Button
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.TextView

/**
 * Arena TV — app de exemplo para TV Box.
 *
 * Abre o painel em tela cheia dentro de uma WebView, aparece no launcher
 * da TV (LEANBACK_LAUNCHER), mantém a tela acesa e permite trocar o endereço
 * apertando MENU no controle.
 *
 * Endereço padrão: BuildConfig.DEFAULT_URL (app/build.gradle.kts).
 * Vazio = painel EMBUTIDO no APK (assets/index.html, modo sem PC — o estado
 * vem da nuvem via GitHub). Preenchido = abre esse endereço (ex.: servidor
 * na rede local). O usuário pode trocar nas configurações do próprio app.
 */
class MainActivity : Activity() {

    companion object {
        private const val PREFS = "arena_tv"
        private const val KEY_URL = "server_url"
        private const val RETRY_MS = 15_000L
    }

    private lateinit var webView: WebView
    private lateinit var errorOverlay: LinearLayout
    private lateinit var errorDetail: TextView
    private lateinit var btnRetry: Button

    private var currentUrl: String = BuildConfig.DEFAULT_URL
    private val retryHandler = Handler(Looper.getMainLooper())
    private val retryRunnable = Runnable {
        if (errorOverlay.visibility == View.VISIBLE) loadPanel()
    }

    /** Vazio = painel embutido no APK; senão, abre a URL configurada. */
    private fun loadPanel() {
        if (currentUrl.isBlank()) {
            webView.loadUrl("file:///android_asset/index.html")
        } else {
            webView.loadUrl(currentUrl)
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        setContentView(R.layout.activity_main)

        webView = findViewById(R.id.webview)
        errorOverlay = findViewById(R.id.errorOverlay)
        errorDetail = findViewById(R.id.errorDetail)
        btnRetry = findViewById(R.id.btnRetry)
        val btnSettings: Button = findViewById(R.id.btnSettings)

        val prefs = getSharedPreferences(PREFS, Context.MODE_PRIVATE)
        currentUrl = intent.getStringExtra("url")
            ?: prefs.getString(KEY_URL, null)?.takeIf { it.isNotBlank() }
            ?: BuildConfig.DEFAULT_URL

        webView.settings.apply {
            javaScriptEnabled = true
            domStorageEnabled = true          // necessário p/ o painel guardar config
            builtInZoomControls = true
            displayZoomControls = false
            loadWithOverviewMode = true
            useWideViewPort = true
        }
        webView.isFocusable = true
        webView.isFocusableInTouchMode = true
        webView.webViewClient = object : WebViewClient() {
            override fun onPageFinished(view: WebView?, url: String?) {
                errorOverlay.visibility = View.GONE
                retryHandler.removeCallbacks(retryRunnable)
            }

            override fun onReceivedError(
                view: WebView?,
                request: WebResourceRequest?,
                error: WebResourceError?
            ) {
                // Só mostra a tela de erro quando quem falhou foi a página principal
                if (request?.isForMainFrame == true) {
                    showError(error?.description?.toString() ?: "Erro de rede")
                }
            }

            @Deprecated("Compatibilidade com Android < 8")
            override fun onReceivedError(
                view: WebView?,
                errorCode: Int,
                description: String?,
                failingUrl: String?
            ) {
                val isPanel = failingUrl == currentUrl ||
                    failingUrl?.startsWith("file:///android_asset/") == true
                if (isPanel) showError(description ?: "Erro $errorCode")
            }

            override fun onReceivedHttpError(
                view: WebView?,
                request: WebResourceRequest?,
                errorResponse: android.webkit.WebResourceResponse?
            ) {
                if (request?.isForMainFrame == true &&
                    (errorResponse?.statusCode ?: 0) >= 500
                ) {
                    showError("O servidor respondeu erro ${errorResponse?.statusCode}")
                }
            }
        }

        btnRetry.setOnClickListener { loadPanel() }
        btnSettings.setOnClickListener { showSettingsDialog() }

        loadPanel()
        webView.requestFocus()
    }

    private fun showError(description: String) {
        val where = if (currentUrl.isBlank()) "painel embutido no app" else currentUrl
        errorDetail.text = "Não consegui abrir o painel.\n\n$description\n\nEndereço: $where"
        errorOverlay.visibility = View.VISIBLE
        btnRetry.requestFocus()
        // Se você ligar o servidor depois, a TV se recupera sozinha:
        retryHandler.removeCallbacks(retryRunnable)
        retryHandler.postDelayed(retryRunnable, RETRY_MS)
    }

    private fun showSettingsDialog() {
        val input = EditText(this).apply {
            setText(currentUrl)
            hint = "Vazio = painel do app (sem PC) ☁"
            setSingleLine(true)
            inputType = android.text.InputType.TYPE_CLASS_TEXT or
                android.text.InputType.TYPE_TEXT_VARIATION_URI
        }
        AlertDialog.Builder(this)
            .setTitle("Endereço do painel")
            .setMessage(
                "Vazio = painel embutido no app (modo sem PC, lê o progresso da nuvem).\n\n" +
                    "Só preencha se quiser abrir outro endereço, ex.: um servidor " +
                    "na rede local: http://192.168.0.10:8080/"
            )
            .setView(input)
            .setPositiveButton("Salvar") { _, _ ->
                val url = input.text.toString().trim()
                val normalized = when {
                    url.isBlank() -> ""
                    url.startsWith("http://") || url.startsWith("https://") -> url
                    else -> "http://$url"
                }
                getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit()
                    .putString(KEY_URL, normalized).apply()
                currentUrl = normalized
                errorOverlay.visibility = View.GONE
                loadPanel()
            }
            .setNeutralButton("Padrão (sem PC)") { _, _ ->
                getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit()
                    .remove(KEY_URL).apply()
                currentUrl = BuildConfig.DEFAULT_URL
                errorOverlay.visibility = View.GONE
                loadPanel()
            }
            .setNegativeButton("Cancelar", null)
            .show()
    }

    override fun onKeyDown(keyCode: Int, event: KeyEvent?): Boolean {
        return when (keyCode) {
            KeyEvent.KEYCODE_MENU -> {          // botão MENU do controle: configurações
                showSettingsDialog(); true
            }
            KeyEvent.KEYCODE_REFRESH -> {       // alguns controles têm "atualizar"
                webView.reload(); true
            }
            else -> super.onKeyDown(keyCode, event)
        }
    }

    @Deprecated("Mantido simples para TV: voltar navega no painel ou sai")
    override fun onBackPressed() {
        when {
            errorOverlay.visibility == View.VISIBLE -> finish()
            webView.canGoBack() -> webView.goBack()
            else -> super.onBackPressed()
        }
    }

    override fun onDestroy() {
        retryHandler.removeCallbacks(retryRunnable)
        webView.destroy()
        super.onDestroy()
    }
}
