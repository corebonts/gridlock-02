package com.gridlock02.app;

import android.app.Activity;
import android.content.res.AssetManager;
import android.os.Build;
import android.os.Bundle;
import android.view.Display;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.window.OnBackInvokedCallback;
import android.window.OnBackInvokedDispatcher;

import java.io.File;

public class MainActivity extends Activity implements SurfaceHolder.Callback {
    static {
        System.loadLibrary("gridlock");
    }

    private SurfaceView surfaceView;
    private Object backCallback;
    private float lastTouchX = 0f, lastTouchY = 0f;
    private boolean touchDown = false;

    private native void nativeInit(AssetManager assets, String saveDir, float refreshHz, boolean hasGamepad);
    private native void nativeSurfaceCreated(Surface surface);
    private native void nativeSurfaceDestroyed();
    private native void nativePause();
    private native void nativeResume();
    private native void nativeDestroy();
    private native void nativeBack();
    private native void nativeKey(int keyCode, boolean down, boolean isGamepad);
    private native void nativeGamepadAxes(float lx, float ly, float rx, float ry, float lt, float rt, float hatX, float hatY);
    private native void nativePointer(float nx, float ny, boolean pressed, boolean clicked, float dx, float dy, float wheel);
    private native void nativeTouch(int pointerId, int action, float nx, float ny);
    private native void nativeMouseButton(int button, boolean down);

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        requestWindowFeature(android.view.Window.FEATURE_NO_TITLE);
        super.onCreate(savedInstanceState);

        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(lp);
        }

        surfaceView = new SurfaceView(this);
        surfaceView.setFocusable(true);
        surfaceView.setFocusableInTouchMode(true);
        surfaceView.getHolder().addCallback(this);
        setContentView(surfaceView);
        surfaceView.requestFocus();

        hideSystemUi();

        float hz = 60.0f;
        Display d = getDisplay();
        if (d != null) {
            hz = d.getRefreshRate();
        }

        File saveBase = getExternalFilesDir(null);
        if (saveBase == null) saveBase = getFilesDir();
        File saveDir = new File(saveBase, "save");
        saveDir.mkdirs();

        boolean hasGamepad = false;
        for (int id : InputDevice.getDeviceIds()) {
            InputDevice dev = InputDevice.getDevice(id);
            if (dev != null) {
                int s = dev.getSources();
                if ((s & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD
                        || (s & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK) {
                    hasGamepad = true;
                    break;
                }
            }
        }

        nativeInit(getAssets(), saveDir.getAbsolutePath(), hz, hasGamepad);

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            OnBackInvokedCallback cb = this::nativeBack;
            backCallback = cb;
            getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
                    OnBackInvokedDispatcher.PRIORITY_DEFAULT, cb);
        }
    }

    private void hideSystemUi() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            getWindow().setDecorFitsSystemWindows(false);
            WindowInsetsController c = getWindow().getInsetsController();
            if (c != null) {
                c.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
                c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        } else {
            getWindow().getDecorView().setSystemUiVisibility(
                    View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                            | View.SYSTEM_UI_FLAG_FULLSCREEN
                            | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                            | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                            | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                            | View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
        }
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) hideSystemUi();
    }

    @Override
    protected void onResume() {
        super.onResume();
        hideSystemUi();
        nativeResume();
    }

    @Override
    protected void onPause() {
        nativePause();
        super.onPause();
    }

    public void finishFromNative() {
        runOnUiThread(this::finishAndRemoveTask);
    }

    @Override
    protected void onDestroy() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU && backCallback != null) {
            getOnBackInvokedDispatcher().unregisterOnBackInvokedCallback((OnBackInvokedCallback) backCallback);
            backCallback = null;
        }
        nativeDestroy();
        super.onDestroy();
        if (isFinishing()) {
            android.os.Process.killProcess(android.os.Process.myPid());
        }
    }

    @SuppressWarnings("deprecation")
    @Override
    public void onBackPressed() {
        nativeBack();
    }

    @Override
    public void surfaceCreated(SurfaceHolder holder) {
        nativeSurfaceCreated(holder.getSurface());
    }

    @Override
    public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
        // EGL surface size is queried directly per frame on the render thread
    }

    @Override
    public void surfaceDestroyed(SurfaceHolder holder) {
        nativeSurfaceDestroyed();
    }

    private static boolean isGamepadEvent(int source, int keyCode) {
        if ((source & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD
                || (source & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK) {
            return true;
        }
        return keyCode == KeyEvent.KEYCODE_BUTTON_A
                || keyCode == KeyEvent.KEYCODE_BUTTON_B
                || keyCode == KeyEvent.KEYCODE_BUTTON_X
                || keyCode == KeyEvent.KEYCODE_BUTTON_Y
                || keyCode == KeyEvent.KEYCODE_BUTTON_L1
                || keyCode == KeyEvent.KEYCODE_BUTTON_R1
                || keyCode == KeyEvent.KEYCODE_BUTTON_L2
                || keyCode == KeyEvent.KEYCODE_BUTTON_R2
                || keyCode == KeyEvent.KEYCODE_BUTTON_THUMBL
                || keyCode == KeyEvent.KEYCODE_BUTTON_THUMBR
                || keyCode == KeyEvent.KEYCODE_BUTTON_START
                || keyCode == KeyEvent.KEYCODE_BUTTON_SELECT
                || keyCode == KeyEvent.KEYCODE_BUTTON_MODE;
    }

    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        int kc = event.getKeyCode();
        if (kc == KeyEvent.KEYCODE_VOLUME_UP || kc == KeyEvent.KEYCODE_VOLUME_DOWN || kc == KeyEvent.KEYCODE_VOLUME_MUTE) {
            return super.dispatchKeyEvent(event);
        }
        if (kc == KeyEvent.KEYCODE_BACK) {
            if (event.getAction() == KeyEvent.ACTION_DOWN && event.getRepeatCount() == 0) {
                nativeBack();
            }
            return true;
        }
        boolean gp = isGamepadEvent(event.getSource(), kc);
        if (event.getAction() == KeyEvent.ACTION_DOWN) {
            if (event.getRepeatCount() == 0) nativeKey(kc, true, gp);
            return true;
        } else if (event.getAction() == KeyEvent.ACTION_UP) {
            nativeKey(kc, false, gp);
            return true;
        }
        return super.dispatchKeyEvent(event);
    }

    private static float getCenteredAxis(MotionEvent ev, InputDevice dev, int axis) {
        float v = ev.getAxisValue(axis);
        if (dev != null) {
            InputDevice.MotionRange range = dev.getMotionRange(axis, ev.getSource());
            if (range != null && Math.abs(v) <= range.getFlat()) return 0f;
        }
        return v;
    }

    private static float getTriggerAxis(MotionEvent ev, InputDevice dev, int primary, int fallback) {
        float v = 0f;
        if (dev != null && dev.getMotionRange(primary, ev.getSource()) != null) {
            v = ev.getAxisValue(primary);
        } else if (dev != null && dev.getMotionRange(fallback, ev.getSource()) != null) {
            v = ev.getAxisValue(fallback);
        } else {
            v = Math.max(ev.getAxisValue(primary), ev.getAxisValue(fallback));
        }
        if (v < 0f) v = 0f;
        if (v > 1f) v = 1f;
        return v;
    }

    @Override
    public boolean dispatchGenericMotionEvent(MotionEvent ev) {
        int src = ev.getSource();
        if ((src & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK
                && ev.getAction() == MotionEvent.ACTION_MOVE) {
            InputDevice dev = ev.getDevice();
            float lx = getCenteredAxis(ev, dev, MotionEvent.AXIS_X);
            float ly = getCenteredAxis(ev, dev, MotionEvent.AXIS_Y);

            // Most modern controllers use AXIS_Z / AXIS_RZ; some use AXIS_RX / AXIS_RY
            float rx = getCenteredAxis(ev, dev, MotionEvent.AXIS_Z);
            float ry = getCenteredAxis(ev, dev, MotionEvent.AXIS_RZ);
            if (Math.abs(rx) < 0.01f && Math.abs(ry) < 0.01f && dev != null
                    && dev.getMotionRange(MotionEvent.AXIS_RX, src) != null
                    && dev.getMotionRange(MotionEvent.AXIS_RY, src) != null) {
                rx = getCenteredAxis(ev, dev, MotionEvent.AXIS_RX);
                ry = getCenteredAxis(ev, dev, MotionEvent.AXIS_RY);
            }

            float lt = getTriggerAxis(ev, dev, MotionEvent.AXIS_LTRIGGER, MotionEvent.AXIS_BRAKE);
            float rt = getTriggerAxis(ev, dev, MotionEvent.AXIS_RTRIGGER, MotionEvent.AXIS_GAS);
            float hatX = ev.getAxisValue(MotionEvent.AXIS_HAT_X);
            float hatY = ev.getAxisValue(MotionEvent.AXIS_HAT_Y);

            nativeGamepadAxes(lx, ly, rx, ry, lt, rt, hatX, hatY);
            return true;
        }
        if ((src & InputDevice.SOURCE_MOUSE) == InputDevice.SOURCE_MOUSE) {
            float w = Math.max(1f, surfaceView.getWidth());
            float h = Math.max(1f, surfaceView.getHeight());
            float nx = ev.getX() / w;
            float ny = ev.getY() / h;
            float wheel = ev.getAction() == MotionEvent.ACTION_SCROLL ? ev.getAxisValue(MotionEvent.AXIS_VSCROLL) * 3f : 0f;
            boolean down = (ev.getButtonState() & MotionEvent.BUTTON_PRIMARY) != 0;
            nativeMouseButton(0, down);
            nativeMouseButton(1, (ev.getButtonState() & MotionEvent.BUTTON_SECONDARY) != 0);
            nativePointer(nx, ny, down, false, 0f, 0f, wheel);
            return true;
        }
        return super.dispatchGenericMotionEvent(ev);
    }

    @Override
    public boolean onTouchEvent(MotionEvent ev) {
        float w = Math.max(1f, surfaceView.getWidth());
        float h = Math.max(1f, surfaceView.getHeight());
        int act = ev.getActionMasked();
        int idx = ev.getActionIndex();

        // Forward full multi-touch events to the native Touch OSD
        if (act == MotionEvent.ACTION_DOWN || act == MotionEvent.ACTION_POINTER_DOWN) {
            int pid = ev.getPointerId(idx);
            nativeTouch(pid, 0, ev.getX(idx) / w, ev.getY(idx) / h);
        } else if (act == MotionEvent.ACTION_MOVE) {
            int count = ev.getPointerCount();
            for (int i = 0; i < count; i++) {
                nativeTouch(ev.getPointerId(i), 1, ev.getX(i) / w, ev.getY(i) / h);
            }
        } else if (act == MotionEvent.ACTION_UP || act == MotionEvent.ACTION_POINTER_UP) {
            int pid = ev.getPointerId(idx);
            nativeTouch(pid, 2, ev.getX(idx) / w, ev.getY(idx) / h);
        } else if (act == MotionEvent.ACTION_CANCEL) {
            int count = ev.getPointerCount();
            for (int i = 0; i < count; i++) {
                nativeTouch(ev.getPointerId(i), 2, ev.getX(i) / w, ev.getY(i) / h);
            }
        }

        // Also forward primary finger pointer events for Title / Pause / City Map menus
        float x = ev.getX();
        float y = ev.getY();
        float nx = x / w;
        float ny = y / h;
        if (act == MotionEvent.ACTION_DOWN) {
            lastTouchX = x;
            lastTouchY = y;
            touchDown = true;
            nativePointer(nx, ny, true, false, 0f, 0f, 0f);
        } else if (act == MotionEvent.ACTION_MOVE) {
            lastTouchX = x;
            lastTouchY = y;
            nativePointer(nx, ny, true, false, 0f, 0f, 0f);
        } else if (act == MotionEvent.ACTION_UP || act == MotionEvent.ACTION_CANCEL) {
            touchDown = false;
            nativePointer(nx, ny, false, act == MotionEvent.ACTION_UP, 0f, 0f, 0f);
        }
        return true;
    }
}
