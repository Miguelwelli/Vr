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
        versionCode = 1
        versionName = "1.0"

        // ★★★ ENDEREÇO PADRÃO DO SERVIDOR ★★★
        // Coloque aqui o IP do PC que roda `node server/server.js` na sua rede.
        // Ex.: "http://192.168.0.10:8080/"
        // (Também dá para trocar depois, dentro do app, apertando MENU no controle.)
        buildConfigField("String", "DEFAULT_URL", "\"http://192.168.0.10:8080/\"")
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
