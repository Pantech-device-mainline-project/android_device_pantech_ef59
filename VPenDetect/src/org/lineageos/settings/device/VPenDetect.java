package org.lineageos.settings.device;

import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.os.IBinder;
import android.os.SystemProperties;
import android.os.UEventObserver;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.preference.PreferenceManager;
import android.util.Log;

public class VPenDetect extends Service
        implements SharedPreferences.OnSharedPreferenceChangeListener {
    private static final String KEY_VPEN_ENABLE = "vpen_enable";
    private static final String KEY_VPEN_MODE = "vpen_mode";

    private static final String LOG_TAG = "V-PEN";
    private static final String PEN_DEVPATH = "DEVPATH=/devices/platform/vpen-detect";

    // The touch HAL switches the touch mode by the pen slot and this
    private static final String PEN_MODE_PROP = "persist.vendor.vpen.mode";

    private static final int LETTER_MODE = 0;
    private static final int DRAW_MODE = 1;

    private SharedPreferences mPrefs;

    private boolean isEnabled() {
        return mPrefs.getBoolean(KEY_VPEN_ENABLE, true);
    }

    private void updatePenMode() {
        int mode = Integer.parseInt(mPrefs.getString(KEY_VPEN_MODE,
                Integer.toString(LETTER_MODE)));
        String value;

        if (!isEnabled()) value = "off";
        else if (mode == DRAW_MODE) value = "draw";
        else value = "letter";

        SystemProperties.set(PEN_MODE_PROP, value);
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    @Override
    public void onCreate() {
        mPrefs = PreferenceManager.getDefaultSharedPreferences(this);
        mPrefs.registerOnSharedPreferenceChangeListener(this);
        updatePenMode();

        mUEventObserver.startObserving(PEN_DEVPATH);

        Log.i(LOG_TAG, "V-Pen Monitor service started");
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        return START_STICKY;
    }

    @Override
    public void onDestroy() {
        mUEventObserver.stopObserving();
        mPrefs.unregisterOnSharedPreferenceChangeListener(this);
        Log.i(LOG_TAG, "V-Pen Monitor service stopped");
    }

    @Override
    public void onSharedPreferenceChanged(SharedPreferences prefs, String key) {
        if (KEY_VPEN_ENABLE.equals(key) || KEY_VPEN_MODE.equals(key)) updatePenMode();
    }

    // A buzz as the pen goes in or out
    private final UEventObserver mUEventObserver = new UEventObserver() {
        @Override
        public void onUEvent(UEvent event) {
            String penState = event.get("PEN_STATE");

            Log.d(LOG_TAG, "Pen " + penState);
            if (penState == null || !isEnabled()) return;

            Vibrator v = (Vibrator) getSystemService(Context.VIBRATOR_SERVICE);
            if (v != null) {
                v.vibrate(VibrationEffect.createOneShot(80,
                        VibrationEffect.DEFAULT_AMPLITUDE));
            }
        }
    };
}
