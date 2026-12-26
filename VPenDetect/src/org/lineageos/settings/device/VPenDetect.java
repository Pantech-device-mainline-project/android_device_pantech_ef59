package org.lineageos.settings.device;

import android.app.Service;
import android.content.Intent;
import android.content.SharedPreferences;
import android.os.IBinder;

import android.os.UEventObserver;
import android.util.Log;

import java.io.FileWriter;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Paths;

import android.os.Build;
import android.content.Context;
import android.os.Vibrator;
import android.os.VibrationEffect;
import android.preference.PreferenceManager;

public class VPenDetect extends Service {
    private Context mContext;
    private static final String KEY_VPEN_ENABLE = "vpen_enable";
    private static final String KEY_VPEN_MODE = "vpen_mode";
    private boolean mVPenEnabled = true;
    private int mVPenMode;

    private static final String LOG_TAG = "V-PEN";
    private static final String PEN_DEVPATH = "DEVPATH=/devices/platform/vpen-detect";
    private static final String PEN_STATE = "/sys/devices/platform/vpen-detect/state";
    private static final String TOUCH_MODE = "/sys/bus/i2c/devices/1-004a/touch_mode";
    private static final String PEN_IN = "IN";
    private static final String PEN_OUT = "OUT";
    private final Object mLock = new Object();

    private static final int LETTER_MODE = 0;
    private static final int DRAW_MODE = 1;

    private static void setTouchMode(int mode) {
        try (FileWriter writer = new FileWriter(TOUCH_MODE)) {
            writer.write(Integer.toString(mode));
        } catch (IOException e) {
            Log.e(LOG_TAG, "Cannot set the touch mode " + mode, e);
        }
    }

    private void loadSettings() {
        SharedPreferences sharedPrefs = PreferenceManager.
                getDefaultSharedPreferences(mContext);

        mVPenEnabled = sharedPrefs.getBoolean(KEY_VPEN_ENABLE, true);
        mVPenMode = Integer.parseInt(sharedPrefs.getString(KEY_VPEN_MODE,
                Integer.toString(LETTER_MODE)));
    }

    // The pen in its slot: the fingers. Out: the pen mode chosen, if enabled.
    private void applyPenState(boolean in) {
        loadSettings();

        if (in || !mVPenEnabled) setTouchMode(0x0);
        else if (mVPenMode == LETTER_MODE) setTouchMode(0x2);
        else if (mVPenMode == DRAW_MODE) setTouchMode(0x3);
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    @Override
    public void onCreate() {
        mContext = this;

        mUEventObserver.startObserving(PEN_DEVPATH);

        // The pen may already be out
        synchronized (mLock) {
            try {
                String state = new String(Files.readAllBytes(Paths.get(PEN_STATE))).trim();
                applyPenState("1".equals(state));
            } catch (IOException e) {
                Log.e(LOG_TAG, "Cannot read the pen state", e);
            }
        }

        Log.i(LOG_TAG, "V-Pen Monitor service started");
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        return START_STICKY;
    }

    @Override
    public void onDestroy() {
        Log.i(LOG_TAG, "V-Pen Monitor service stopped");
    }

    private final UEventObserver mUEventObserver = new UEventObserver() {
        @Override
        public void onUEvent(UEvent event) {
            synchronized (mLock) {
                String penState = event.get("PEN_STATE");

                if (PEN_IN.equals(penState)) {
                    Log.d(LOG_TAG, "CONNECTED");
                    applyPenState(true);
                } else if (PEN_OUT.equals(penState)) {
                    Log.d(LOG_TAG, "DISCONNECTED");
                    applyPenState(false);
                } else {
                    return;
                }

                if (mVPenEnabled) {
                    Vibrator v = (Vibrator) getSystemService(Context.VIBRATOR_SERVICE);
                    assert v != null;
                    if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                        v.vibrate(VibrationEffect.createOneShot(80,
                                VibrationEffect.DEFAULT_AMPLITUDE));
                    } else {
                        v.vibrate(80);
                    }
                }
            }
        }
    };
}
