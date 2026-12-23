package com.sensitivex.app;

import android.app.Activity;
import android.content.Intent;
import android.database.Cursor;
import android.graphics.Color;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Bundle;
import android.provider.OpenableColumns;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ScaleGestureDetector;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.util.Locale;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public final class MainActivity extends Activity {
    private static final int REQUEST_OPEN_MODEL = 1001;
    private static final int MAX_MODEL_BYTES = 256 * 1024 * 1024;

    private static final int BG = Color.rgb(12, 15, 22);
    private static final int PANEL = Color.rgb(22, 27, 38);
    private static final int PANEL_LIGHT = Color.rgb(29, 36, 49);
    private static final int TEXT = Color.rgb(238, 242, 249);
    private static final int MUTED = Color.rgb(145, 157, 177);
    private static final int ACCENT = Color.rgb(89, 214, 184);

    static {
        System.loadLibrary("sensitivex_native");
    }

    private static native String nativeGetVersion();
    private native String nativeLoadModel(byte[] modelBytes);
    private native int[] nativeRenderModel(int width, int height);
    private native void nativeOrbit(float yawDelta, float pitchDelta);
    private native void nativeZoom(float factor);
    private ModelViewport modelViewport;

    private final ExecutorService ioExecutor = Executors.newSingleThreadExecutor();
    private TextView status;
    private TextView fileName;
    private TextView fileDetails;
    private Button openButton;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().setStatusBarColor(BG);
        getWindow().setNavigationBarColor(BG);
        getWindow().getDecorView().setSystemUiVisibility(0);

        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.setBackgroundColor(BG);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(dp(20), dp(18), dp(20), dp(24));
        scroll.addView(root);

        LinearLayout header = new LinearLayout(this);
        header.setGravity(Gravity.CENTER_VERTICAL);
        header.setOrientation(LinearLayout.HORIZONTAL);

        LinearLayout brand = new LinearLayout(this);
        brand.setOrientation(LinearLayout.VERTICAL);
        TextView title = label("SensitiveX", 27, TEXT, true);
        TextView subtitle = label("GOLDSRC MODEL STUDIO", 10, MUTED, true);
        subtitle.setLetterSpacing(0.16f);
        brand.addView(title);
        brand.addView(subtitle);
        header.addView(brand, new LinearLayout.LayoutParams(0, -2, 1));

        TextView version = label("BETA", 11, ACCENT, true);
        version.setGravity(Gravity.CENTER);
        version.setPadding(dp(12), dp(7), dp(12), dp(7));
        version.setBackground(shape(PANEL_LIGHT, 18));
        header.addView(version);
        root.addView(header, margins(0, 0, 0, 22));

        TextView section = label("РОБОЧИЙ ПРОСТІР", 11, MUTED, true);
        section.setLetterSpacing(0.12f);
        root.addView(section, margins(0, 0, 0, 10));

        LinearLayout viewer = new LinearLayout(this);
        viewer.setOrientation(LinearLayout.VERTICAL);
        viewer.setGravity(Gravity.CENTER);
        viewer.setPadding(dp(18), dp(26), dp(18), dp(26));
        viewer.setBackground(shape(PANEL, 22));

        modelViewport = new ModelViewport();
        viewer.addView(modelViewport, new LinearLayout.LayoutParams(-1, dp(300)));

        TextView viewportTag = label("3D VIEWPORT", 10, ACCENT, true);
        viewportTag.setLetterSpacing(0.14f);
        viewportTag.setGravity(Gravity.CENTER);
        viewportTag.setPadding(dp(12), dp(7), dp(12), dp(7));
        viewportTag.setBackground(shape(BG, 14));
        viewer.addView(viewportTag, margins(0, 22, 0, 0));
        root.addView(viewer, margins(0, 0, 0, 18));

        LinearLayout fileCard = card();
        TextView fileHeading = label("ПОТОЧНИЙ ФАЙЛ", 10, MUTED, true);
        fileHeading.setLetterSpacing(0.12f);
        fileCard.addView(fileHeading);
        fileName = label("Модель не вибрана", 15, TEXT, true);
        fileName.setMaxLines(2);
        fileCard.addView(fileName, margins(0, 9, 0, 3));
        fileDetails = label("Формат підтримки: GoldSrc MDL v10", 12, MUTED, false);
        fileCard.addView(fileDetails);
        root.addView(fileCard, margins(0, 0, 0, 14));

        LinearLayout statusCard = card();
        LinearLayout statusHeader = new LinearLayout(this);
        statusHeader.setGravity(Gravity.CENTER_VERTICAL);
        TextView statusTitle = label("СТАН СИСТЕМИ", 10, MUTED, true);
        statusTitle.setLetterSpacing(0.12f);
        statusHeader.addView(statusTitle, new LinearLayout.LayoutParams(0, -2, 1));
        TextView ready = label("● READY", 10, ACCENT, true);
        statusHeader.addView(ready);
        statusCard.addView(statusHeader);
        status = label(nativeGetVersion(), 12, TEXT, false);
        status.setTextIsSelectable(true);
        statusCard.addView(status, margins(0, 10, 0, 0));
        root.addView(statusCard, margins(0, 0, 0, 18));

        TextView toolsHeading = label("ІНСТРУМЕНТИ", 10, MUTED, true);
        toolsHeading.setLetterSpacing(0.12f);
        root.addView(toolsHeading, margins(0, 0, 0, 10));

        LinearLayout tools = new LinearLayout(this);
        tools.setOrientation(LinearLayout.HORIZONTAL);
        tools.addView(toolTile("↻", "Обертання"), new LinearLayout.LayoutParams(0, dp(76), 1));
        tools.addView(toolTile("＋", "Масштаб"), spacedWeight());
        tools.addView(toolTile("▦", "Текстури"), spacedWeight());
        root.addView(tools, margins(0, 0, 0, 20));

        openButton = new Button(this);
        openButton.setAllCaps(false);
        openButton.setText("＋   Відкрити MDL-файл");
        openButton.setTextSize(15);
        openButton.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        openButton.setTextColor(BG);
        openButton.setBackground(shape(ACCENT, 16));
        openButton.setMinHeight(dp(54));
        openButton.setOnClickListener(view -> openModelPicker());
        root.addView(openButton, new LinearLayout.LayoutParams(-1, dp(56)));

        TextView footer = label("SensitiveX  •  Android  •  GoldSrc", 10, MUTED, false);
        footer.setGravity(Gravity.CENTER);
        root.addView(footer, margins(0, 18, 0, 0));

        setContentView(scroll);
    }


    private final class ModelViewport extends View {
        private final Paint paint = new Paint(Paint.FILTER_BITMAP_FLAG);
        private final ScaleGestureDetector scaleDetector;
        private Bitmap frame;
        private float lastX, lastY;
        private boolean dragging;

        ModelViewport() {
            super(MainActivity.this);
            setBackground(shape(BG, 16));
            scaleDetector = new ScaleGestureDetector(MainActivity.this,
                    new ScaleGestureDetector.SimpleOnScaleGestureListener() {
                        @Override public boolean onScale(ScaleGestureDetector detector) {
                            nativeZoom(1.0f / detector.getScaleFactor());
                            invalidate();
                            return true;
                        }
                    });
        }

        @Override protected void onDraw(Canvas canvas) {
            super.onDraw(canvas);
            int w = Math.max(1, Math.min(640, getWidth()));
            int h = Math.max(1, Math.min(640, getHeight()));
            int[] pixels = nativeRenderModel(w, h);
            if (pixels == null || pixels.length != w * h) {
                paint.setColor(MUTED);
                paint.setTextAlign(Paint.Align.CENTER);
                paint.setTextSize(dp(14));
                canvas.drawText("Відкрийте GoldSrc .MDL", getWidth()/2f, getHeight()/2f, paint);
                paint.setTextSize(dp(10));
                canvas.drawText("3D-перегляд з'явиться тут", getWidth()/2f, getHeight()/2f+dp(24), paint);
                return;
            }
            if (frame == null || frame.getWidth()!=w || frame.getHeight()!=h)
                frame = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
            frame.setPixels(pixels, 0, w, 0, 0, w, h);
            canvas.drawBitmap(frame, null, new android.graphics.Rect(0,0,getWidth(),getHeight()), paint);
        }

        @Override public boolean onTouchEvent(MotionEvent event) {
            scaleDetector.onTouchEvent(event);
            switch (event.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    lastX=event.getX(); lastY=event.getY(); dragging=true; return true;
                case MotionEvent.ACTION_MOVE:
                    if (dragging && event.getPointerCount()==1 && !scaleDetector.isInProgress()) {
                        nativeOrbit((event.getX()-lastX)*0.55f, (event.getY()-lastY)*0.45f);
                        invalidate();
                    }
                    lastX=event.getX(); lastY=event.getY(); return true;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_CANCEL:
                    dragging=false; return true;
                default: return true;
            }
        }
    }

    private LinearLayout card() {
        LinearLayout layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        layout.setPadding(dp(16), dp(15), dp(16), dp(15));
        layout.setBackground(shape(PANEL, 18));
        return layout;
    }

    private View toolTile(String icon, String caption) {
        LinearLayout tile = new LinearLayout(this);
        tile.setOrientation(LinearLayout.VERTICAL);
        tile.setGravity(Gravity.CENTER);
        tile.setBackground(shape(PANEL_LIGHT, 16));
        TextView symbol = label(icon, 22, ACCENT, false);
        symbol.setGravity(Gravity.CENTER);
        TextView text = label(caption, 11, TEXT, true);
        text.setGravity(Gravity.CENTER);
        tile.addView(symbol);
        tile.addView(text, margins(0, 4, 0, 0));
        tile.setOnClickListener(v -> Toast.makeText(this,
                "Інструмент стане доступним після підключення 3D-керування",
                Toast.LENGTH_SHORT).show());
        return tile;
    }

    private LinearLayout.LayoutParams spacedWeight() {
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(0, dp(76), 1);
        params.leftMargin = dp(9);
        return params;
    }

    private TextView label(String value, int size, int color, boolean bold) {
        TextView text = new TextView(this);
        text.setText(value);
        text.setTextSize(size);
        text.setTextColor(color);
        if (bold) text.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        return text;
    }

    private GradientDrawable shape(int color, int radius) {
        GradientDrawable drawable = new GradientDrawable();
        drawable.setColor(color);
        drawable.setCornerRadius(dp(radius));
        return drawable;
    }

    private LinearLayout.LayoutParams margins(int left, int top, int right, int bottom) {
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(-1, -2);
        params.setMargins(dp(left), dp(top), dp(right), dp(bottom));
        return params;
    }

    private int dp(int value) {
        return (int) (value * getResources().getDisplayMetrics().density + 0.5f);
    }

    private void openModelPicker() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        intent.putExtra(Intent.EXTRA_TITLE, "Вибрати GoldSrc модель");
        startActivityForResult(intent, REQUEST_OPEN_MODEL);
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != REQUEST_OPEN_MODEL || resultCode != RESULT_OK
                || data == null || data.getData() == null) return;

        Uri uri = data.getData();
        String displayName = queryDisplayName(uri);
        if (!displayName.toLowerCase(Locale.ROOT).endsWith(".mdl")) {
            status.setText("Виберіть файл GoldSrc із розширенням .mdl");
            return;
        }

        openButton.setEnabled(false);
        openButton.setText("Читаю модель…");
        status.setText("Читаю " + displayName + "…");
        fileName.setText(displayName);
        fileDetails.setText("Формат: GoldSrc MDL • Перевірка файлу…");

        ioExecutor.execute(() -> {
            try {
                byte[] bytes = readModel(uri);
                String result = nativeLoadModel(bytes);
                runOnUiThread(() -> {
                    status.setText(result);
                    fileDetails.setText("GoldSrc MDL • " + (bytes.length / 1024) + " КБ");
                    modelViewport.invalidate();
                    openButton.setEnabled(true);
                    openButton.setText("＋   Відкрити інший MDL-файл");
                });
            } catch (IOException | SecurityException exception) {
                runOnUiThread(() -> {
                    status.setText("Не вдалося відкрити файл: " + exception.getMessage());
                    fileDetails.setText("Перевірте доступ до файлу та спробуйте ще раз.");
                    openButton.setEnabled(true);
                    openButton.setText("＋   Спробувати ще раз");
                });
            }
        });
    }

    private String queryDisplayName(Uri uri) {
        try (Cursor cursor = getContentResolver().query(
                uri, new String[]{OpenableColumns.DISPLAY_NAME}, null, null, null)) {
            if (cursor != null && cursor.moveToFirst()) {
                int index = cursor.getColumnIndex(OpenableColumns.DISPLAY_NAME);
                if (index >= 0) return cursor.getString(index);
            }
        } catch (RuntimeException ignored) {
            // Fall back to the URI when a provider does not expose a display name.
        }
        String segment = uri.getLastPathSegment();
        return segment == null ? "model.mdl" : segment;
    }

    private byte[] readModel(Uri uri) throws IOException {
        try (InputStream input = getContentResolver().openInputStream(uri);
             ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            if (input == null) throw new IOException("Провайдер не відкрив файл");
            byte[] buffer = new byte[32 * 1024];
            int total = 0;
            int count;
            while ((count = input.read(buffer)) != -1) {
                if (count > MAX_MODEL_BYTES - total) {
                    throw new IOException("Файл перевищує ліміт 256 МБ");
                }
                output.write(buffer, 0, count);
                total += count;
            }
            if (total == 0) throw new IOException("Файл порожній");
            return output.toByteArray();
        }
    }

    @Override
    protected void onDestroy() {
        ioExecutor.shutdown();
        super.onDestroy();
    }
}
