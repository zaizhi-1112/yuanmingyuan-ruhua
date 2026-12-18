package cn.ruhua.garden1786.pico;

import android.app.Activity;
import android.os.Bundle;
import android.os.Build;
import android.os.Environment;
import android.os.Handler;
import android.os.Looper;
import android.content.ContentValues;
import android.content.res.AssetManager;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.Matrix;
import android.net.Uri;
import android.provider.MediaStore;
import android.opengl.GLES30;
import android.opengl.GLUtils;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.WindowManager;
import android.widget.TextView;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public final class Garden extends Activity {
    private native int enter(AssetManager assets,boolean measure);
    private static native void signal(int state);
    private TextView hint;
    private boolean loaded, entered, failed;
    private final Handler main=new Handler(Looper.getMainLooper());
    private final ExecutorService pictures=Executors.newSingleThreadExecutor();
    private final ExecutorService export=Executors.newSingleThreadExecutor();
    @Override protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        hint=new TextView(this);
        hint.setBackgroundColor(Color.rgb(15,28,47));
        hint.setTextColor(Color.rgb(250,221,162));
        hint.setGravity(Gravity.CENTER);
        hint.setTextSize(24);
        hint.setLineSpacing(10,1.22f);
        String[] starting={"正在打开三园，戴好头显看向正前方","正在開啟三園，請戴好頭戴裝置看向正前方",
            "Opening the gardens. Look straight ahead.","Ouverture des jardins. Regardez droit devant.",
            "Opening the gardens. Look straight ahead.","Gärten werden geöffnet. Bitte nach vorn schauen.",
            "Apertura dei giardini. Guarda davanti a te.","Сады открываются. Смотрите прямо.",
            "開園中です。正面を向いてください。","A kertek megnyitása. Nézz előre."};
        int choice=getSharedPreferences("visit",MODE_PRIVATE).getInt("uiLanguage",0);
        hint.setText("圆明园入画\n"+starting[choice>=0&&choice<starting.length?choice:0]);
        setContentView(hint);
        try {
            System.loadLibrary("openxr_loader");
            System.loadLibrary("ruhua");
            signal(5);
            loaded=true;
        } catch (LinkageError err) { report(1); }
    }
    private void report(int result) {
        if(isDestroyed()||isFinishing())return;
        if(result==0){finish();return;}
        failed=true;
        String[] tips={"","未能载入 PICO OpenXR。请在 PICO 4 Ultra 上重装完整的原生版。",
            "未能开启头显模式。请确认 PICO OS 已更新至 5.13 或更高，再从应用库打开。",
            "头显没有分配到双眼画面。请先退出其他沉浸应用，再重新打开。",
            "未能连接手柄。请在系统中配对左右手柄后重新进入。",
            "园景没有完整载入。请退出其他应用，核对安装包后重试。",
            "头显显示被中断。请回到应用库重新打开。","","上一场游园正在退出。稍等片刻，从应用库重新打开。"};
        hint.setText((result>0&&result<tips.length?tips[result]:tips[6])+"\n按返回键退出");
    }
    @Override protected void onResume(){
        super.onResume();
        if(!loaded||failed)return;
        signal(2);
        if(!entered){
            entered=true;
            new Thread(()->{
                int code=enter(getAssets(),getIntent().getBooleanExtra("ruhua_check",false));
                if(theatre!=null)theatre.close();
                recordStop();
                releaseDecoder();
                pictures.shutdown();
                export.shutdown();
                main.post(()->report(code));
            },"Garden XR").start();
        }
    }
    @Override protected void onPause(){
        if(loaded&&!failed)signal(3);
        super.onPause();
    }
    @Override protected void onDestroy(){
        if(loaded&&entered&&!failed)signal(4);
        if(!entered){pictures.shutdown();export.shutdown();}
        super.onDestroy();
    }
    @Override public void onBackPressed(){
        if(loaded&&entered&&!failed)signal(1);else finish();
    }
    @Override public boolean onKeyDown(int key,KeyEvent e) {
        if(key==KeyEvent.KEYCODE_BACK&&entered&&!failed)return true;
        return super.onKeyDown(key,e);
    }
    @Override public boolean onKeyUp(int key,KeyEvent e){
        if(key==KeyEvent.KEYCODE_BACK){onBackPressed();return true;}
        return super.onKeyUp(key,e);
    }
    // Only one large decode can be in flight. The render thread never waits for JPEG I/O.
    private boolean reading,stopped;
    private Bitmap pending;
    private synchronized void releaseDecoder(){
        stopped=true;if(pending!=null)pending.recycle();pending=null;
    }
    private synchronized boolean request(String image,int edge) {
        if(stopped||reading||pending!=null)return false;
        reading=true;
        pictures.execute(()->{
            Bitmap img=null;
            try {
                String name="art/"+image;
                BitmapFactory.Options info=new BitmapFactory.Options();
                info.inJustDecodeBounds=true;
                try(InputStream in=getAssets().open(name)){BitmapFactory.decodeStream(in,null,info);}
                info.inJustDecodeBounds=false;info.inPreferredConfig=Bitmap.Config.ARGB_8888;
                info.inSampleSize=1;
                while(Math.max(info.outWidth,info.outHeight)>edge*info.inSampleSize)info.inSampleSize*=2;
                try(InputStream in=getAssets().open(name)){img=BitmapFactory.decodeStream(in,null,info);}
            } catch(IOException|RuntimeException|OutOfMemoryError ignored){}
            synchronized(Garden.this){
                if(stopped){if(img!=null)img.recycle();}else pending=img;
                reading=false;
            }
        });
        return true;
    }
    private int transfer(){
        Bitmap bitmap;
        synchronized(this){
            if(reading)return 0;
            bitmap=pending;pending=null;
        }
        if(bitmap==null)return -1;
        try{
            int size=bitmap.getWidth()*65536+bitmap.getHeight();
            GLUtils.texImage2D(GLES30.GL_TEXTURE_2D,0,bitmap,0);
            return size;
        }catch(RuntimeException err){return -1;}
        finally{bitmap.recycle();}
    }
    private String loadBook(){return getSharedPreferences("visit",MODE_PRIVATE).getString("album","");}
    private void remember(String s){
        android.content.SharedPreferences.Editor edit=getSharedPreferences("visit",MODE_PRIVATE).edit();
        int i=s.indexOf("|R1/");
        if(i>=0&&i+4<s.length())edit.putInt("uiLanguage",s.charAt(i+4)-'0');
        edit.putString("album",s).apply();
    }
    private volatile int lastPhoto;
    private int photoState(){return lastPhoto;}
    private boolean savePhoto(ByteBuffer rgba,int w,int h){
        if(lastPhoto==1||w<=0||h<=0)return false;
        Bitmap data;
        try{
            data=Bitmap.createBitmap(w,h,Bitmap.Config.ARGB_8888);
            data.setHasAlpha(false);
            data.copyPixelsFromBuffer(rgba);
        }catch(RuntimeException|OutOfMemoryError err){lastPhoto=-1;return false;}
        lastPhoto=1;
        export.execute(()->{
            Bitmap upright=null;
            try{
                Matrix flip=new Matrix();flip.preScale(1,-1);
                upright=Bitmap.createBitmap(data,0,0,w,h,flip,false);
                writePhoto(upright);lastPhoto=2;
            }catch(IOException|RuntimeException|OutOfMemoryError err){lastPhoto=-1;}
            finally{if(upright!=null&&upright!=data)upright.recycle();data.recycle();}
        });
        return true;
    }
    private void writePhoto(Bitmap frame) throws IOException {
        String name="Yuanmingyuan-"+System.currentTimeMillis()+".jpg";
        if(Build.VERSION.SDK_INT>=29){
            ContentValues meta=new ContentValues();
            meta.put(MediaStore.Images.Media.DISPLAY_NAME,name);
            meta.put(MediaStore.Images.Media.MIME_TYPE,"image/jpeg");
            meta.put(MediaStore.Images.Media.RELATIVE_PATH,Environment.DIRECTORY_PICTURES+"/Ruhua");
            meta.put(MediaStore.Images.Media.IS_PENDING,1);
            Uri item=getContentResolver().insert(MediaStore.Images.Media.EXTERNAL_CONTENT_URI,meta);
            if(item==null)throw new IOException();
            try(OutputStream stream=getContentResolver().openOutputStream(item)){
                if(stream==null||!frame.compress(Bitmap.CompressFormat.JPEG,96,stream))throw new IOException();
            }
            meta.clear();meta.put(MediaStore.Images.Media.IS_PENDING,0);
            if(getContentResolver().update(item,meta,null,null)<1)throw new IOException();
        }else{
            File root=getExternalFilesDir(Environment.DIRECTORY_PICTURES);
            if(root==null)throw new IOException();
            try(OutputStream stream=new FileOutputStream(new File(root,name))){
                if(!frame.compress(Bitmap.CompressFormat.JPEG,96,stream))throw new IOException();
            }
        }
    }
    private Clip clip;
    private boolean recordStart(boolean sound){
        if(clip!=null&&clip.state()>0&&clip.state()<4)return false;
        try{
            clip=new Clip(this,sound);new Thread(clip,"Garden MP4").start();return true;
        }catch(RuntimeException|OutOfMemoryError err){clip=null;return false;}
    }
    private int recordFrame(ByteBuffer raw,ByteBuffer pcm,int number){
        return clip==null?-1:clip.put(raw,pcm,number);
    }
    private int recordState(){return clip==null?0:clip.state();}
    private void recordStop(){if(clip!=null)clip.finish();}
    private int recordLast(){return getSharedPreferences("visit",MODE_PRIVATE).getInt("length",0);}
    private Theatre theatre;
    private void stopFilm(){if(theatre!=null)theatre.stop();}
    private boolean beginFilm(int tex,int ms){
        if(theatre==null)theatre=new Theatre(this);
        return theatre.begin(tex,ms);
    }
    private void filmKeys(boolean run,int ms,float volume){
        if(theatre!=null)theatre.keys(run,ms,volume);
    }
    private int advanceFilm(float[] matrix,boolean timing){
        return theatre==null?-1:theatre.advance(matrix,timing);
    }
}
