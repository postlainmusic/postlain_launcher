package com.postlain.launcher;
import android.content.*;
import org.json.*;
import java.util.*;
final class InstalledAppStore {
 private static final String PREF="postlain_installed_apps",KEY="entries";
 static final class Entry{final String pkg,label;Entry(String p,String l){pkg=p;label=l;}}
 static List<Entry> load(Context c){ArrayList<Entry> out=new ArrayList<>();try{JSONArray a=new JSONArray(c.getSharedPreferences(PREF,Context.MODE_PRIVATE).getString(KEY,"[]"));for(int i=0;i<a.length();i++){JSONObject o=a.getJSONObject(i);String p=o.optString("package",""),l=o.optString("label","");if(!p.isEmpty()&&!l.isEmpty())out.add(new Entry(p,l));}}catch(JSONException ignored){}return out;}
 static boolean add(Context c,String pkg,String label){if(pkg==null||pkg.isEmpty()||label==null||label.isEmpty())return false;List<Entry> e=load(c);for(Entry x:e)if(x.pkg.equals(pkg))return true;e.add(new Entry(pkg,label));return save(c,e);}
 static boolean remove(Context c,String pkg){List<Entry> e=load(c);boolean changed=e.removeIf(x->x.pkg.equals(pkg));return !changed||save(c,e);}
 static void opened(Context c,String pkg){
  List<Entry> apps=load(c);
  for(int i=1;i<apps.size();++i)if(apps.get(i).pkg.equals(pkg)){
   apps.add(0,apps.remove(i));save(c,apps);return;
  }
 }
 private static boolean save(Context c,List<Entry> e){try{JSONArray a=new JSONArray();for(Entry x:e){JSONObject o=new JSONObject();o.put("package",x.pkg);o.put("label",x.label);a.put(o);}return c.getSharedPreferences(PREF,Context.MODE_PRIVATE).edit().putString(KEY,a.toString()).commit();}catch(JSONException ex){return false;}}
 private InstalledAppStore(){}
}
