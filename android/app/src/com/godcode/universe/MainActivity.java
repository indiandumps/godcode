package com.godcode.universe;

import android.app.Activity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.ContentValues;
import android.content.Context;
import android.content.Intent;
import android.graphics.Color;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.MediaStore;
import android.util.Base64;
import android.view.View;
import android.view.ViewGroup;
import android.webkit.JavascriptInterface;
import android.webkit.ValueCallback;
import android.webkit.WebChromeClient;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.Toast;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;

public class MainActivity extends Activity {
    private static final int FILE_CHOOSER = 42;
    private WebView web;
    private ValueCallback<Uri[]> fileCallback;
    private boolean viewingSource = false;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().setStatusBarColor(Color.parseColor("#090a11"));
        getWindow().setNavigationBarColor(Color.parseColor("#090a11"));

        web = new WebView(this);
        web.setLayoutParams(new ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        web.setBackgroundColor(Color.parseColor("#090a11"));

        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setAllowFileAccess(true);
        s.setAllowContentAccess(true);
        s.setLoadWithOverviewMode(true);
        s.setUseWideViewPort(true);
        s.setBuiltInZoomControls(false);
        s.setDisplayZoomControls(false);
        s.setMediaPlaybackRequiresUserGesture(false);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            s.setSafeBrowsingEnabled(true);
        }

        web.setWebViewClient(new WebViewClient());
        web.setWebChromeClient(new WebChromeClient() {
            @Override
            public boolean onShowFileChooser(WebView view, ValueCallback<Uri[]> callback,
                                             FileChooserParams params) {
                if (fileCallback != null) fileCallback.onReceiveValue(null);
                fileCallback = callback;
                Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                intent.addCategory(Intent.CATEGORY_OPENABLE);
                intent.setType("*/*");
                intent.putExtra(Intent.EXTRA_MIME_TYPES,
                        new String[]{"application/json", "text/plain", "*/*"});
                try {
                    startActivityForResult(intent, FILE_CHOOSER);
                } catch (Exception e) {
                    fileCallback = null;
                    toast("No file picker available");
                    return false;
                }
                return true;
            }
        });
        web.addJavascriptInterface(new Bridge(), "GodcodeAndroid");
        web.setDownloadListener((url, userAgent, contentDisposition, mimeType, length) ->
                toast("Use Save world or the camera button inside GODCODE"));

        // Keep the UI clear of the status / navigation bars (edge-to-edge on Android 15).
        web.setOnApplyWindowInsetsListener((view, insets) -> {
            view.setPadding(0, insets.getSystemWindowInsetTop(), 0,
                    insets.getSystemWindowInsetBottom());
            return insets;
        });

        setContentView(web);
        if (savedInstanceState == null) {
            web.loadUrl("file:///android_asset/index.html");
        } else {
            web.restoreState(savedInstanceState);
        }
    }

    private void toast(String msg) {
        runOnUiThread(() -> Toast.makeText(this, msg, Toast.LENGTH_LONG).show());
    }

    private String readAsset(String name) throws Exception {
        try (InputStream in = getAssets().open(name);
             ByteArrayOutputStream out = new ByteArrayOutputStream()) {
            byte[] buf = new byte[16384];
            int n;
            while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
            return new String(out.toByteArray(), StandardCharsets.UTF_8);
        }
    }

    private static String esc(String text) {
        return text.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;");
    }

    private void showCppSource() {
        runOnUiThread(() -> {
            try {
                String cpp = readAsset("Godcode.cpp");
                String page = "<!doctype html><html><head><meta charset='utf-8'>"
                        + "<meta name='viewport' content='width=device-width,initial-scale=1'>"
                        + "<title>Godcode.cpp</title><style>"
                        + "body{margin:0;background:#090a11;color:#e4e3ea;font-family:system-ui,sans-serif}"
                        + "header{position:sticky;top:0;background:#0e0f16;border-bottom:1px solid #272933;"
                        + "padding:12px 14px;display:flex;gap:8px;align-items:center;flex-wrap:wrap}"
                        + "b{letter-spacing:2px;margin-right:auto}button{background:#baa4ff;color:#19132b;"
                        + "border:0;border-radius:9px;padding:9px 13px;font-weight:600}"
                        + "button.alt{background:#191a24;color:#e5e5f1;border:1px solid #333441}"
                        + "pre{margin:0;padding:14px;font:12px/1.55 ui-monospace,Consolas,monospace;"
                        + "white-space:pre;overflow:auto}</style></head><body>"
                        + "<header><b>GODCODE.CPP</b>"
                        + "<button onclick='GodcodeAndroid.copyCpp()'>Copy</button>"
                        + "<button class='alt' onclick='GodcodeAndroid.saveCpp()'>Save .cpp</button>"
                        + "<button class='alt' onclick='GodcodeAndroid.shareCpp()'>Share</button>"
                        + "<button class='alt' onclick='GodcodeAndroid.backToApp()'>Back to app</button>"
                        + "</header><pre>" + esc(cpp) + "</pre></body></html>";
                viewingSource = true;
                web.loadDataWithBaseURL("file:///android_asset/", page, "text/html", "utf-8", null);
            } catch (Exception e) {
                toast("Could not open Godcode.cpp");
            }
        });
    }

    private void saveBytes(String name, String mime, byte[] bytes) {
        try {
            String safe = name.replaceAll("[^A-Za-z0-9._-]", "_");
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
                ContentValues values = new ContentValues();
                values.put(MediaStore.Downloads.DISPLAY_NAME, safe);
                values.put(MediaStore.Downloads.MIME_TYPE,
                        mime == null || mime.isEmpty() ? "application/octet-stream" : mime);
                values.put(MediaStore.Downloads.RELATIVE_PATH,
                        Environment.DIRECTORY_DOWNLOADS + "/GODCODE");
                Uri uri = getContentResolver().insert(
                        MediaStore.Downloads.EXTERNAL_CONTENT_URI, values);
                if (uri == null) throw new Exception("insert failed");
                try (OutputStream out = getContentResolver().openOutputStream(uri)) {
                    if (out == null) throw new Exception("open failed");
                    out.write(bytes);
                }
                toast("Saved to Downloads/GODCODE/" + safe);
            } else {
                File dir = new File(getExternalFilesDir(Environment.DIRECTORY_DOWNLOADS), "GODCODE");
                if (!dir.exists()) dir.mkdirs();
                File file = new File(dir, safe);
                try (FileOutputStream out = new FileOutputStream(file)) {
                    out.write(bytes);
                }
                toast("Saved: " + file.getAbsolutePath());
            }
        } catch (Exception e) {
            toast("Save failed: " + e.getMessage());
        }
    }

    public class Bridge {
        @JavascriptInterface
        public void saveFile(String name, String mime, String base64) {
            try {
                saveBytes(name, mime, Base64.decode(base64, Base64.DEFAULT));
            } catch (Exception e) {
                toast("Save failed");
            }
        }

        @JavascriptInterface
        public void openCppSource() {
            showCppSource();
        }

        @JavascriptInterface
        public void backToApp() {
            runOnUiThread(() -> {
                viewingSource = false;
                web.loadUrl("file:///android_asset/index.html");
            });
        }

        @JavascriptInterface
        public void copyCpp() {
            try {
                ClipboardManager cm = (ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE);
                cm.setPrimaryClip(ClipData.newPlainText("Godcode.cpp", readAsset("Godcode.cpp")));
                toast("Godcode.cpp copied");
            } catch (Exception e) {
                toast("Copy failed");
            }
        }

        @JavascriptInterface
        public void saveCpp() {
            try {
                saveBytes("Godcode.cpp", "text/plain",
                        readAsset("Godcode.cpp").getBytes(StandardCharsets.UTF_8));
            } catch (Exception e) {
                toast("Save failed");
            }
        }

        @JavascriptInterface
        public void shareCpp() {
            try {
                Intent intent = new Intent(Intent.ACTION_SEND);
                intent.setType("text/plain");
                intent.putExtra(Intent.EXTRA_SUBJECT, "Godcode.cpp");
                intent.putExtra(Intent.EXTRA_TEXT, readAsset("Godcode.cpp"));
                startActivity(Intent.createChooser(intent, "Share Godcode.cpp"));
            } catch (Exception e) {
                toast("Share failed");
            }
        }
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == FILE_CHOOSER && fileCallback != null) {
            Uri[] result = null;
            if (resultCode == RESULT_OK && data != null && data.getData() != null) {
                result = new Uri[]{data.getData()};
            }
            fileCallback.onReceiveValue(result);
            fileCallback = null;
        }
    }

    @Override
    public void onBackPressed() {
        if (viewingSource) {
            viewingSource = false;
            web.loadUrl("file:///android_asset/index.html");
        } else if (web.canGoBack()) {
            web.goBack();
        } else {
            super.onBackPressed();
        }
    }

    @Override
    protected void onSaveInstanceState(Bundle outState) {
        super.onSaveInstanceState(outState);
        web.saveState(outState);
    }

    @Override
    protected void onPause() {
        web.onPause();
        super.onPause();
    }

    @Override
    protected void onResume() {
        super.onResume();
        web.onResume();
    }

    @Override
    protected void onDestroy() {
        if (web != null) {
            ViewGroup parent = (ViewGroup) web.getParent();
            if (parent != null) parent.removeView(web);
            web.destroy();
        }
        super.onDestroy();
    }
}
