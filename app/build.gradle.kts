plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}
val bachiNdkVersion: String? = providers.gradleProperty("bachiNdkVersion").orNull
val bachiEngineDir: String? = providers.gradleProperty("bachiEngineDir").orNull
android {
    namespace = "com.bachiai.app"
    compileSdk = 36
    if (!bachiNdkVersion.isNullOrBlank()) ndkVersion = bachiNdkVersion
    defaultConfig {
        applicationId = "com.bachiai.app"
        minSdk = 26
        targetSdk = 36
        versionCode = 3
        versionName = "0.4.0-offline-chat"
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild {
            cmake {
                arguments("-DANDROID_STL=c++_static", "-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON")
                if (!bachiEngineDir.isNullOrBlank()) arguments("-DBACHI_ENGINE_DIR=$bachiEngineDir")
            }
        }
    }
    buildTypes {
        release {
            isMinifyEnabled = false
            proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"), "proguard-rules.pro")
        }
    }
    externalNativeBuild { cmake { path = file("src/main/cpp/CMakeLists.txt") } }
    packaging { jniLibs { useLegacyPackaging = false } }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions { jvmTarget = "17" }
}
dependencies {
    implementation("androidx.core:core-ktx:1.15.0")
    implementation("androidx.appcompat:appcompat:1.7.1")
    implementation("com.google.android.material:material:1.13.0")
    implementation("androidx.activity:activity-ktx:1.10.0")
    implementation("androidx.recyclerview:recyclerview:1.4.0")
    implementation("androidx.constraintlayout:constraintlayout:2.2.1")
    testImplementation("junit:junit:4.13.2")
}
