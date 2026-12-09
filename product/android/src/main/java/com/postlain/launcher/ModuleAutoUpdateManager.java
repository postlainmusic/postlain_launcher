package com.postlain.launcher;

import android.app.Activity;
import android.content.SharedPreferences;
import android.util.Log;
import org.json.JSONArray;
import org.json.JSONObject;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.concurrent.Executor;

/**
 * Shared background updater for downloadable POSTLAIN artifacts.
 * APK entries stay owned by ProductUpdateManager/PackageInstaller.
 * Module/data entries are verified and atomically promoted by DistributionCoordinator.
 */
final class ModuleAutoUpdateManager {
    private static final String TAG="POSTLAIN-ModuleUpdate";
    private static final String PREFS="postlain_module_versions";
    private final Activity activity;
    private final Executor worker;
    private final DistributionCoordinator distribution;
    private boolean running;

    private static final class Candidate {
        final String id;
        final long version;
        Candidate(String i,long v){id=i;version=v;}
    }

    ModuleAutoUpdateManager(Activity a,Executor w,DistributionCoordinator d){
        activity=a;worker=w;distribution=d;
    }

    synchronized void check(long platformAbi){
        if(running||platformAbi<=0||distribution==null)return;
        running=true;
        worker.execute(()->discover(platformAbi));
    }

    private void discover(long platformAbi){
        try{
            if(!ReleaseCatalogTrust.provisioned()||BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN.isEmpty())
                throw new SecurityException("distribution trust not provisioned");
            JSONArray catalog=new JSONArray(new String(
                DistributionCatalogClient.fetch(BuildConfig.POSTLAIN_DISTRIBUTION_ORIGIN,262144),
                StandardCharsets.UTF_8));
            ArrayList<Candidate> queue=new ArrayList<>();
            HashSet<String> ids=new HashSet<>();
            SharedPreferences versions=activity.getSharedPreferences(PREFS,Activity.MODE_PRIVATE);
            for(int i=0;i<catalog.length();i++){
                JSONObject e=catalog.getJSONObject(i);
                String id=e.optString("id","");
                int kind=e.optInt("kind",-1);
                long version=e.optLong("version",-1);
                if(id.isEmpty()||kind==2||version<=0)continue;
                if(!ids.add(id))throw new SecurityException("duplicate module artifact");
                if(version>versions.getLong(id,0))queue.add(new Candidate(id,version));
            }
            activity.runOnUiThread(()->installNext(queue,0,platformAbi));
        }catch(Exception ex){
            Log.w(TAG,"catalog check deferred: "+safe(ex));
            finish();
        }
    }

    private void installNext(ArrayList<Candidate> queue,int index,long platformAbi){
        if(index>=queue.size()){finish();return;}
        Candidate c=queue.get(index);
        long current=activity.getSharedPreferences(PREFS,Activity.MODE_PRIVATE).getLong(c.id,0);
        distribution.install(c.id,current,platformAbi,(ok,reason)->{
            if(ok){
                activity.getSharedPreferences(PREFS,Activity.MODE_PRIVATE).edit().putLong(c.id,c.version).apply();
                Log.i(TAG,"updated "+c.id+" to "+c.version);
            }else{
                // One bad/temporarily unavailable module must not block the rest.
                Log.w(TAG,"update deferred for "+c.id+": "+reason);
            }
            installNext(queue,index+1,platformAbi);
        });
    }

    private synchronized void finish(){running=false;}
    private static String safe(Exception ex){String s=ex.getMessage();return s==null?ex.getClass().getSimpleName():s;}
}
