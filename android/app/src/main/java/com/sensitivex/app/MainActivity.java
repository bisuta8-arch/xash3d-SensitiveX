package com.sensitivex.app;

import android.app.Activity;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.os.Bundle;
import android.provider.OpenableColumns;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.util.Locale;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public final class MainActivity extends Activity {
    private static final int REQUEST_OPEN_MODEL = 1001;
    private static final int MAX_MODEL_BYTES = 256 * 1024 * 1024;

    static {
        System.loadLibrary("sensitivex_native");
    }

    private static native String nativeGetVersion();
    private native String nativeLoadModel(byte[] modelBytes);

    private final ExecutorService ioExecutor = Executors.newSingleThreadExecutor();
    private TextView status;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setGravity(Gravity.CENTER);
        root.setPadding(32, 32, 32, 32);

        TextView title = new TextView(this);
        title.setText("SensitiveX");
        title.setTextSize(30);
        title.setGravity(Gravity.CENTER);

        status = new TextView(this);
        status.setText(nativeGetVersion());
        status.setTextSize(16);
        status.setGravity(Gravity.CENTER);

        Button openButton = new Button(this);
        openButton.setText("Відкрити модель .mdl");
        openButton.setOnClickListener(view -> openModelPicker());

        root.addView(title);
        root.addView(status);
        root.addView(openButton);
        setContentView(root);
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
                || data == null || data.getData() == null) {
            return;
        }

        Uri uri = data.getData();
        String displayName = queryDisplayName(uri);
        if (!displayName.toLowerCase(Locale.ROOT).endsWith(".mdl")) {
            status.setText("Виберіть файл GoldSrc із розширенням .mdl");
            return;
        }

        status.setText("Читаю " + displayName + "…");
        ioExecutor.execute(() -> {
            try {
                byte[] bytes = readModel(uri);
                String result = nativeLoadModel(bytes);
                runOnUiThread(() -> status.setText(displayName + "\n" + result));
            } catch (IOException | SecurityException exception) {
                runOnUiThread(() -> status.setText(
                        "Не вдалося відкрити файл: " + exception.getMessage()));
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
