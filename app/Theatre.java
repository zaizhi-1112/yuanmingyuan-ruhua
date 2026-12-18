package cn.ruhua.garden1786.pico;

import android.content.Context;
import android.content.res.AssetFileDescriptor;
import android.graphics.SurfaceTexture;
import android.media.MediaPlayer;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.os.Handler;
import android.os.HandlerThread;
import android.view.Surface;
import java.io.File;
import java.io.IOException;
import java.util.concurrent.atomic.AtomicBoolean;

/** One looper owns each player, from construction to release.
 * Only the OpenGL thread consumes external texture frames. */
final class Theatre {
    private final Context app;
    private HandlerThread looper;
    private Handler worker;
    private Shot current;

    Theatre(Context host){app=host.getApplicationContext();}

    private static final class Shot {
        final Context app;
        final SurfaceTexture pixels;
        final Surface output;
        final AtomicBoolean fresh=new AtomicBoolean();
        final AtomicBoolean measuring=new AtomicBoolean();
        volatile boolean closed;
        volatile int state,position;
        // Accessed only on the decoder's looper after publication.
        MediaPlayer player;
        boolean ready,play;
        int seek;
        float volume;
        final boolean local;

        Shot(Context host,Handler worker,int tex,int ms){
            app=host;
            seek=position=Math.max(0,ms);local=ms<0;
            pixels=new SurfaceTexture(tex);
            try{
                pixels.setOnFrameAvailableListener(s->{if(!closed)fresh.set(true);},worker);
                output=new Surface(pixels);
            }catch(RuntimeException|OutOfMemoryError e){pixels.release();throw e;}
        }
        void open(){
            if(closed)return;
            try{
                player=new MediaPlayer();
                player.setSurface(output);
                if(local){
                    String saved=app.getSharedPreferences("visit",Context.MODE_PRIVATE).getString("latest_clip","");
                    Uri id=Uri.parse(saved);
                    if("content".equals(id.getScheme())&&"media".equals(id.getAuthority())){
                        try(AssetFileDescriptor f=app.getContentResolver().openAssetFileDescriptor(id,"r")){
                            if(f==null)throw new IOException();
                            player.setDataSource(f.getFileDescriptor());
                        }
                    }else if(Build.VERSION.SDK_INT<29&&"file".equals(id.getScheme())){
                        File dir=app.getExternalFilesDir(Environment.DIRECTORY_MOVIES);
                        File copy=new File(id.getPath()).getCanonicalFile();
                        if(dir==null||!dir.getCanonicalFile().equals(copy.getParentFile()))throw new IOException();
                        player.setDataSource(copy.getPath());
                    }else throw new IOException();
                }else{
                    try(AssetFileDescriptor f=app.getAssets().openFd("film.mp4")){
                        player.setDataSource(f.getFileDescriptor(),f.getStartOffset(),f.getLength());
                    }
                }
                if(closed)return;
                player.setOnPreparedListener(p->{
                    if(p!=player||closed||state<0)return;
                    ready=true;state=1;
                    command(play,seek>0?seek:-1,volume);
                });
                player.setOnErrorListener((p,a,b)->{if(p==player&&!closed)fail();return true;});
                player.setOnCompletionListener(p->{if(p==player&&!closed&&state>=0){state=2;play=false;}});
                player.prepareAsync();
            }catch(IOException|RuntimeException|OutOfMemoryError e){fail();}
        }
        void fail(){
            state=-1;ready=false;
            MediaPlayer old=player;player=null;
            if(old!=null)try{old.release();}catch(RuntimeException ignored){}
        }
        void command(boolean run,int ms,float gain){
            if(closed||state<0)return;
            play=run;volume=gain;
            if(ms>=0){seek=position=ms;state=ready?1:0;}
            if(!ready)return;
            try{
                player.setVolume(gain,gain);
                if(ms>=0)player.seekTo(ms,MediaPlayer.SEEK_CLOSEST);
                if(play&&!player.isPlaying())player.start();
                if(!play&&player.isPlaying())player.pause();
            }catch(RuntimeException e){fail();}
        }
        void measure(){
            try{if(ready&&!closed)position=Math.max(0,player.getCurrentPosition());}
            catch(RuntimeException e){fail();}
            finally{measuring.set(false);}
        }
        void release(){
            fail();
            output.release();
            pixels.release();
        }
    }

    boolean begin(int tex,int ms){
        stop();
        try{
            if(worker==null){
                looper=new HandlerThread("Garden Cinema");
                looper.start();
                worker=new Handler(looper.getLooper());
            }
            current=new Shot(app,worker,tex,ms);
            if(worker.post(current::open))return true;
        }catch(RuntimeException|OutOfMemoryError ignored){}
        stop();
        return false;
    }
    void keys(boolean run,int target,float gain){
        Shot s=current;
        if(s!=null)worker.post(()->s.command(run,target,gain));
    }
    int advance(float[] matrix,boolean timing){
        Shot s=current;
        if(s==null||s.state<0)return -1;
        try{
            boolean has=s.fresh.getAndSet(false);
            if(has){s.pixels.updateTexImage();s.pixels.getTransformMatrix(matrix);}
            if(timing&&s.measuring.compareAndSet(false,true))worker.post(s::measure);
            int state=s.state;
            return state<0?-1:(has?1<<20:0)|(state<<17)|(s.position&131071);
        }catch(RuntimeException e){stop();return -1;}
    }
    void stop(){
        Shot s=current;current=null;
        if(s!=null){
            s.closed=true;
            if(!worker.post(s::release))s.release();
        }
    }
    void close(){
        stop();
        if(looper!=null)looper.quitSafely();
    }
}
