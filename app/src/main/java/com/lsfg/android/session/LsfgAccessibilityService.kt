package com.lsfg.android.session

import android.accessibilityservice.AccessibilityService
import android.view.accessibility.AccessibilityEvent

/**
 * Required declaration so the user can enable the "LSFG Touch Passthrough" service
 * from Settings → Accessibility. The gesture-forwarding implementation is still
 * stubbed; the service additionally drives the Automatic Overlay feature by
 * forwarding TYPE_WINDOW_STATE_CHANGED events to [AutoOverlayController].
 */
class LsfgAccessibilityService : AccessibilityService() {

    override fun onAccessibilityEvent(event: AccessibilityEvent?) {
        if (event == null) return
        if (event.eventType != AccessibilityEvent.TYPE_WINDOW_STATE_CHANGED) return
        val pkg = event.packageName?.toString() ?: return
        if (pkg == packageName) return
        // Game assistant / system UI overlays fire TYPE_WINDOW_STATE_CHANGED
        // while the real target app stays resumed. Forwarding those packages
        // as the foreground app makes the launcher sheet show "Game Assistant"
        // and triggers the session auto-stop timer.
        if (pkg in AUXILIARY_OVERLAY_PACKAGES) return
        LsfgLog.i(TAG, "a11y foreground -> $pkg")
        AutoOverlayController.onForegroundPackage(this, pkg)
    }

    override fun onInterrupt() = Unit

    companion object {
        private const val TAG = "LsfgA11y"

        private val AUXILIARY_OVERLAY_PACKAGES = setOf(
            "com.android.systemui",
            "com.oplus.games",               // ColorOS 游戏助手 / 游戏空间浮条
            "com.coloros.gamesettings",
            "com.coloros.floatassistant",
            "com.coloros.assistantscreen",
            "com.coloros.lockassistant",
        )

        @Volatile
        var instance: LsfgAccessibilityService? = null
            private set
    }

    override fun onServiceConnected() {
        super.onServiceConnected()
        instance = this
        AutoOverlayController.init(applicationContext)
    }

    override fun onUnbind(intent: android.content.Intent?): Boolean {
        instance = null
        return super.onUnbind(intent)
    }
}
