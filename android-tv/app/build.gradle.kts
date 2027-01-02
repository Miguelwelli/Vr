plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

android {
    namespace = "br.com.exemplo.arenatv"
    compileSdk = 34

    defaultConfig {
        applicationId = "br.com.exemplo.arenatv"
        minSdk = 21            // Android 5.0+ — roda nas TV Box mais simples
        targetSdk = 34
        versionCode = 2
        versionName = "1.1"

        // ★★★ ENDEREÇO PADRÃO DO PAINEL ★★★
        // VAZIO ("" = padrão) = painel EMBUTIDO no app (assets/), modo sem PC:
        // o app abre direto e busca o progresso na nuvem (GitHub) pela internet.
        // Se um dia quiser usar um servidor na rede local, coloque o endereço dele,
        // ex.: "http://192.168.0.10:8080/"  (também dá para trocar apertando MENU no controle.)
        buildConfigField("String", "DEFAULT_URL", "\"\"")
    }

    buildTypes {
        release {
            isMinifyEnabled = false
            proguardFiles(
                getDefaultProguardFile("proguard-android-optimize.txt"),
                "proguard-rules.pro"
            )
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions {
        jvmTarget = "17"
    }

    buildFeatures {
        buildConfig = true
    }
}

// Sem dependências externas de propósito: só a WebView do Android.
// Assim o APK compila rápido e roda em qualquer TV Box.
dependencies {}
