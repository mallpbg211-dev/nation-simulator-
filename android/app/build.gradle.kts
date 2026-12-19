plugins {
    id("com.android.application")
}

android {
    namespace = "com.nationsimulator.app"
    compileSdk = 34
    ndkVersion = "26.1.10909125"

    defaultConfig {
        applicationId = "com.nationsimulator.app"
        minSdk = 21
        targetSdk = 34
        versionCode = 1
        versionName = "0.1.0-phase1"

        ndk {
            abiFilters += "armeabi-v7a"
        }

        externalNativeBuild {
            cmake {
                arguments(
                    "-DANDROID_PLATFORM=android-21",
                    "-DANDROID_STL=c++_static",
                    "-DNS_BUILD_APP=ON",
                    "-DNS_BUILD_HOST_TESTS=OFF"
                )
            }
        }
    }

    buildTypes {
        debug {
            isDebuggable = true
            isJniDebuggable = true
        }
        release {
            isMinifyEnabled = false
        }
    }

    sourceSets {
        getByName("main") {
            assets.srcDirs(file("../../assets"))
        }
    }

    externalNativeBuild {
        cmake {
            path = file("../../CMakeLists.txt")
            version = "3.22.1"
        }
    }
}
