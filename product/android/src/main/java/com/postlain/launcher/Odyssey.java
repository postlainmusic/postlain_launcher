package com.postlain.launcher;

import android.content.Context;
import android.graphics.*;
import android.graphics.drawable.Drawable;
import android.view.*;
import android.widget.*;
import android.text.TextPaint;
import android.text.TextUtils;
import java.nio.charset.StandardCharsets;
import java.util.Locale;
import java.util.HashMap;
import java.util.Map;

/** Android presentation of reconciled Experience nodes. The engine owns actions,
 * navigation and focus. No drawing on the native SurfaceHolder. */
final class Odyssey extends FrameLayout {
    interface Activate {void at(float x,float y);}
    private final Activate activate;
    java.util.function.IntConsumer options;
    private final int[] glow=new int[4];
    private final Bitmap sky;
    private final Paint image=new Paint(Paint.FILTER_BITMAP_FLAG|Paint.DITHER_FLAG);
    private final Paint shade=new Paint();
    private final Paint focusPaint=new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RectF focusRect=new RectF();
    private final Map<Integer,Bitmap> icons=new HashMap<>();
    private final HashMap<Integer,Tile> nodes=new HashMap<>();
    private final boolean vi;
    private int page,hero,focus,palette=-1;
    private boolean wide,contrast,quiet;
    private float unit,scale=1;
    private int accent;
    private static final int WHITE=PostlainThemeTokens.TEXT_PRIMARY,
        SOFT=PostlainThemeTokens.TEXT_SECONDARY,
        DARK=PostlainThemeTokens.TEXT_DARK;
    private static final Typeface REGULAR=Typeface.create("sans-serif",0),
        MEDIUM=Typeface.create("sans-serif-medium",0),BOLD=Typeface.create("sans-serif",Typeface.BOLD);
    private int muted(){return PostlainThemeTokens.mutedText(contrast);}
    Odyssey(Context c,Activate listener){
        super(c);activate=listener;
        vi="vi".equals(c.getResources().getConfiguration().getLocales().get(0).getLanguage());
        sky=BitmapFactory.decodeResource(c.getResources(),R.drawable.odyssey);
        setWillNotDraw(false);setClipChildren(false);setClipToPadding(false);setVisibility(GONE);
    }
    void shelf(int[][] pixels){
        icons.clear();
        for(int i=0;i<pixels.length;i++)if(pixels[i]!=null)
            icons.put(i,Bitmap.createBitmap(pixels[i],384,384,Bitmap.Config.ARGB_8888));
        for(int i=0;i<4;i++){
            glow[i]=0;
            if(!icons.containsKey(i))continue;
            int red=0,green=0,blue=0,count=0;
            for(int y=24;y<384;y+=24)for(int x=24;x<384;x+=24){
                int pixel=pixels[i][y*384+x],r=Color.red(pixel),g=Color.green(pixel),b=Color.blue(pixel);
                if(Color.alpha(pixel)<192||Math.max(r,Math.max(g,b))-Math.min(r,Math.min(g,b))<45)continue;
                red+=r;green+=g;blue+=b;++count;
            }
            if(count>0)glow[i]=PostlainThemeTokens.withAlpha(
                Color.rgb(red/count,green/count,blue/count),
                PostlainThemeTokens.BLOOM_ALPHA_FOCUS);
        }
        invalidate();
        for(Tile t:nodes.values())if(t.key>=7300&&t.key<7304)t.invalidate();
    }
    void clearScene(){
        animate().cancel();
        for(Tile t:nodes.values())t.animate().cancel();
        setVisibility(GONE);setAlpha(1);page=0;removeAllViews();nodes.clear();
    }
    private void colors(int p){
        if(palette==p)return;
        palette=p;
        accent=PostlainThemeTokens.accentForPalette(p);
        ColorMatrix m=new ColorMatrix();
        if(p==1)m.set(new float[]{.5f,0,.12f,0,0, .08f,.4f,.6f,0,0, 0,.24f,.74f,0,0, 0,0,0,1,0});
        if(p==2)m.set(new float[]{.95f,0,.27f,0,0, .14f,.8f,0,0,0, .13f,0,.54f,0,0, 0,0,0,1,0});
        if(p==3)m.setSaturation(.05f);
        image.setColorFilter(p==0?null:new ColorMatrixColorFilter(m));
    }
    String tr(String s){
        if(!vi)return s;
        switch(s){
            case "Add apps":return "Thêm app";case "Search apps":return "Tìm ứng dụng";
            case "Apps and folders":return "Ứng dụng và thư mục";case "Library · Tap to pin or unpin":return "Thư viện · Chạm để ghim hoặc bỏ ghim";
            case "Close":return "Đóng";case "Default launcher":return "Màn hình chính mặc định";
            case "Cancel":return "Hủy";case "Continue":return "Tiếp tục";case "Save":return "Lưu";case "Open":return "Mở";
            case "Game options":return "Tùy chọn trò chơi";case "Search games":return "Tìm trò chơi";case "Search POSTLAIN":return "Tìm trong POSTLAIN";
            case "Sign out of POSTLAIN ID?":return "Đăng xuất khỏi POSTLAIN ID?";
            case "Enter new device code":return "Nhập mã máy mới";case "Paste transfer payload":return "Dán dữ liệu chuyển máy";
            case "POSTLAIN update":return "Cập nhật POSTLAIN";case "Gaming Overlay":return "Thanh công cụ trò chơi";
            case "Settings":return "Cài đặt"; case "System":return "Hệ thống";
            case "Search":return "Tìm kiếm";case "Apps":return "Ứng dụng";
            case "Add":return "Thêm";case "Library":return "Thư viện";case "Files":return "Tệp";
            case "Games":return "Trò chơi";case "Play":return "Chơi";case "Options":return "Tùy chọn";
            case "Inbox":return "Hộp thư";case "Edit":return "Sửa";case "Back":return "Quay lại";
            case "Add games":return "Thêm game";case "Browse":return "Duyệt";
            case "RECENTLY PLAYED":return "ĐÃ CHƠI GẦN ĐÂY";case "PINNED GAME":return "TRÒ CHƠI ĐÃ GHIM";
            case "QUICK LAUNCH":return "MỞ NHANH";case "GET STARTED":return "BẮT ĐẦU";
            case "Your game library":return "Thư viện game";case "Tap a game to play":return "Chạm vào trò chơi để mở";
            case "Add installed games or open a game file":return "Thêm trò chơi trên máy hoặc mở tệp game";
            case "Display":return "Hiển thị";case "Accessibility":return "Trợ năng";case "Account & system":return "Tài khoản và hệ thống";
            case "Mode":return "Chế độ";case "UI scale":return "Cỡ giao diện";
            case "High contrast":return "Tương phản cao";case "Reduced motion":return "Giảm chuyển động";
            case "Updates":return "Cập nhật"; case "Refresh ID":return "Làm mới ID";case "Move device":return "Chuyển máy";
            case "Receive ID":return "Nhận ID";case "Sign out":return "Đăng xuất";case "Undo last change":return "Hoàn tác";
            case "Universal Library":return "Thư viện tệp";case "All":return "Tất cả";case "Newest":return "Mới nhất";
            case "Recent":return "Gần đây";case "Remove":return "Gỡ";case "Next":return "Tiếp";case "Previous":return "Trước";
            case "Manage games":return "Quản lý game";case "All games":return "Tất cả game";case "Game files":return "Tệp game";
            case "Reset":return "Đặt lại";case "Notifications":return "Thông báo";case "No notifications":return "Chưa có thông báo";
            case "Universal Hub":return "Hệ thống";case "Technology Center":return "Thông tin thiết bị";case "Technology":return "Thiết bị";
            case "Switch mode":return "Đổi chế độ";case "Add to Library":return "Thêm vào thư viện";case "Clear search":return "Xóa tìm kiếm";
            case "No content yet. Add a file; nothing is scanned automatically.":return "Chọn Thêm để mở tệp trên thiết bị";
            case "Choose Manage games or Files to add games":return "Chọn Quản lý game hoặc Tệp để thêm trò chơi";
            case "No matching games":return "Không tìm thấy trò chơi";
            case "Music":return "Nhạc";case "Images":return "Ảnh";case "Docs":return "Tài liệu";case "Other":return "Khác";
            case "Off":return "Tắt";case "On":return "Bật";
        }
        return s;
    }
    void present(byte[] packet,int route,int w,int h,int rw,int rh){
        if(packet==null||route==0||w<=0||h<=0){clearScene();return;}
        String[] rows=new String(packet,StandardCharsets.UTF_8).split("\n");
        String[] header=rows[0].split(" ");
        int oldHero=hero;
        boolean enter=page!=route||wide!=(w>h);
        wide=w>h;page=route;unit=Math.min(w,h);
        focus=Integer.parseInt(header[0]);hero=Integer.parseInt(header[1]);scale=Float.parseFloat(header[2]);
        quiet=header[3].equals("1");contrast=header[4].equals("1");colors(Integer.parseInt(header[5])&3);
        if(enter){removeAllViews();nodes.clear();}
        for(Tile t:nodes.values())t.keep=false;
        PostlainThemeTokens.MotionQuality mq=PostlainThemeTokens.resolveMotionQuality(quiet,0);
        for(int n=1;n<rows.length;n++){
            String[] row=rows[n].split(" ",7);
            int k=Integer.parseInt(row[0]);
            int x=Math.round(Float.parseFloat(row[1])*w/rw),y=Math.round(Float.parseFloat(row[2])*h/rh);
            int width=Math.max(1,Math.round(Float.parseFloat(row[3])*w/rw)),height=Math.max(1,Math.round(Float.parseFloat(row[4])*h/rh));
            Tile t=nodes.get(k);
            if(t==null){t=new Tile(k);nodes.put(k,t);addView(t);}
            t.keep=true;t.label=row.length==7?row[6]:"";t.active=row[5].equals("1");
            LayoutParams bounds=new LayoutParams(width,height);bounds.leftMargin=x;bounds.topMargin=y;
            t.setLayoutParams(bounds);
            t.setClickable(t.active);t.setFocusable(false);
            t.setContentDescription(t.description());
            t.setImportantForAccessibility(t.active||!t.label.isEmpty()?IMPORTANT_FOR_ACCESSIBILITY_YES:IMPORTANT_FOR_ACCESSIBILITY_NO);
            t.invalidate();
            if(!quiet&&!enter&&oldHero!=hero&&(k==7411||k==7410||k==7412)){
                t.animate().cancel();
                t.setAlpha(k==7411?.35f:.55f);
                t.setTranslationY(unit*(k==7411?.018f:.010f));
                t.animate().alpha(1f).translationY(0f)
                    .setDuration(PostlainThemeTokens.heroDurationMs(mq))
                    .setInterpolator(PostlainThemeTokens.heroCrossfadeInterpolator())
                    .start();
            }
        }
        java.util.Iterator<Tile> it=nodes.values().iterator();
        while(it.hasNext()){Tile t=it.next();if(!t.keep){t.animate().cancel();removeView(t);it.remove();}}
        setVisibility(VISIBLE);invalidate();
        if(enter&&!quiet){
            long dur=PostlainThemeTokens.enterDurationMs(mq);
            for(Tile t:nodes.values()){
                t.animate().cancel();
                t.setAlpha(0f);
                t.setTranslationY(unit*.016f);
                t.animate().alpha(1f).translationY(0f)
                    .setDuration(dur)
                    .setInterpolator(PostlainThemeTokens.easeOutInterpolator())
                    .start();
            }
        }else if(quiet){
            for(Tile t:nodes.values()){
                t.animate().cancel();
                t.setAlpha(1f);t.setTranslationY(0f);t.setScaleX(1f);t.setScaleY(1f);
            }
        }
    }
    private void veil(Canvas c,float x,float y,int[] colors,float[] stops){
        shade.setShader(new LinearGradient(0,0,x,y,colors,stops,Shader.TileMode.CLAMP));
        c.drawRect(0,0,getWidth(),getHeight(),shade);shade.setShader(null);
    }
    private float focusRadiusFor(Tile t,float th,float outset){
        if(t.key>=7300&&t.key<7304)return th*.23f+outset;
        if(t.key==7400||t.key==7401||(t.key==70&&!wide)||t.key==62||t.key==32||t.key==63)return th*.5f+outset;
        if(wide&&(t.key==7103||t.key==7105||t.key==73))return th*.5f+outset;
        return Math.min(th*.36f,.04f*unit)+outset;
    }
    @Override protected void dispatchDraw(Canvas c){
        super.dispatchDraw(c);
        Tile focused=nodes.get(focus);
        if(focused==null||!focused.active||!focused.keep||focused.getVisibility()!=VISIBLE)return;
        float tw=focused.getWidth(),th=focused.getHeight();
        if(tw<=0||th<=0)return;
        float cx=focused.getLeft()+tw*.5f+focused.getTranslationX();
        float cy=focused.getTop()+th*.5f+focused.getTranslationY();
        float sw=tw*focused.getScaleX(),sh=th*focused.getScaleY();
        float outset=unit*PostlainThemeTokens.FOCUS_RING_OUTSET_FACTOR;
        focusRect.set(cx-sw*.5f-outset,cy-sh*.5f-outset,cx+sw*.5f+outset,cy+sh*.5f+outset);
        float rad=focusRadiusFor(focused,sh,outset);
        focusPaint.setStyle(Paint.Style.STROKE);
        focusPaint.setStrokeCap(Paint.Cap.ROUND);
        focusPaint.setStrokeJoin(Paint.Join.ROUND);
        int glowColor=PostlainThemeTokens.focusGlowColor(contrast,accent);
        if(glowColor!=0){
            focusPaint.setColor(PostlainThemeTokens.withAlpha(glowColor,
                Math.round(PostlainThemeTokens.BLOOM_ALPHA_FOCUS*focused.getAlpha())));
            focusPaint.setStrokeWidth(Math.max(2f,unit*PostlainThemeTokens.FOCUS_RING_GLOW_WIDTH_FACTOR));
            c.drawRoundRect(focusRect,rad,rad,focusPaint);
        }
        int ringColor=PostlainThemeTokens.focusRingColor(contrast,accent);
        focusPaint.setColor(PostlainThemeTokens.withAlpha(ringColor,Math.round(255f*focused.getAlpha())));
        focusPaint.setStrokeWidth(Math.max(1.5f,unit*PostlainThemeTokens.FOCUS_RING_WIDTH_FACTOR));
        c.drawRoundRect(focusRect,rad,rad,focusPaint);
    }
    @Override protected void onDraw(Canvas c){
        float w=getWidth(),h=getHeight();
        c.drawColor(PostlainThemeTokens.SURFACE_BASE);
        boolean home=page==1;
        if(sky!=null){
            float factor=Math.max(w/sky.getWidth(),(wide?h:h*.62f)/sky.getHeight());
            float bw=sky.getWidth()*factor,bh=sky.getHeight()*factor;
            float x=wide?(w-bw)*.75f:Math.max(w-bw,Math.min(0,w*.748f-bw*.718f));
            float y=wide?(h-bh)*.44f:0;
            c.drawBitmap(sky,null,new RectF(x,y,x+bw,y+bh),image);
        }
        if(home&&wide){
            veil(c,w,0,new int[]{
                PostlainThemeTokens.heroScrimColor(0x050812,PostlainThemeTokens.HERO_SCRIM_ALPHA),
                PostlainThemeTokens.heroScrimColor(0x050916,PostlainThemeTokens.HERO_SCRIM_MID_ALPHA),
                0x00050916},new float[]{0,.36f,.68f});
            veil(c,0,h,new int[]{
                0xc8070b18,0x10080712,0x00050912,
                PostlainThemeTokens.heroScrimColor(0x060911,PostlainThemeTokens.HERO_SCRIM_BOTTOM_ALPHA),
                0xff060912},new float[]{0,.185f,.49f,.87f,1});
            if(!contrast&&hero>=0&&hero<4&&glow[hero]!=0){
                shade.setShader(new RadialGradient(w*.16f,h*.74f,h*.69f,glow[hero],Color.TRANSPARENT,Shader.TileMode.CLAMP));
                c.drawRect(0,0,w,h,shade);shade.setShader(null);
            }
        }else if(home){
            veil(c,w,0,new int[]{0xb2090e20,0x04060914},null);
            veil(c,0,h,new int[]{0xc0080c19,0x00070c15,0x23070b15,0xfa080d18,0xff080c16},new float[]{0,.16f,.32f,.59f,.615f});
        }else{
            c.drawColor(contrast?0xf5070a11:0xd9080d1b);
            veil(c,0,h,new int[]{0x34070b18,PostlainThemeTokens.SURFACE_BASE},null);
        }
        if(contrast)c.drawColor(0x88000000);
    }
    private final class Tile extends View {
        final int key;
        String label="";
        boolean active,keep;
        final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.FILTER_BITMAP_FLAG);
        final TextPaint ink=new TextPaint(Paint.ANTI_ALIAS_FLAG|Paint.SUBPIXEL_TEXT_FLAG);
        final RectF box=new RectF();
        float w,h;
        Tile(int id){
            super(Odyssey.this.getContext());key=id;
            if(id>=7300&&id<7304)setOnLongClickListener(v->{
                if(!active||!keep||page!=1||options==null)return false;
                options.accept(key-7300);return true;
            });
            setOnClickListener(v->{
                if(active&&keep&&page!=0)activate.at(getLeft()+getWidth()*.5f,getTop()+getHeight()*.5f);
            });
        }
        @Override public CharSequence getAccessibilityClassName(){
            return active?Button.class.getName():TextView.class.getName();
        }
        String description(){
            if(page==5&&key>=80&&key<=83){String[] a=label.split(": ",2);if(a.length==2)return tr(a[0])+", "+tr(a[1]);}
            if(page==2&&key==61&&vi)return label.replace(" items, page "," mục, trang ").replace("No results for ","Không tìm thấy ").replace(" result(s) for "," kết quả cho ").replace("No content yet. Add a file; nothing is scanned automatically.","Chọn Thêm để mở tệp trên thiết bị");
            if(page==2&&key>=1000&&key<2000)return label;
            if(key==70)return label;
            if(key==7411&&!label.equals("Your game library"))return label;
            if(key>=7300&&key<7304)return label;
            if(page==6&&key==160&&label.contains(" "))return tr("Library")+label.substring(label.indexOf(" "));
            if(page==6&&key==32)return label.replace("Play  /  ",tr("Play")+"   ·   ");
            if(page==6&&key>=4000&&key<4005)return label.replaceFirst("^(Android|File) +/ +","");
            return tr(label);
        }
        @Override public void setPressed(boolean pressed){
            super.setPressed(pressed);
            if(!active)return;
            if(quiet){setScaleX(1f);setScaleY(1f);return;}
            PostlainThemeTokens.MotionQuality mq=PostlainThemeTokens.resolveMotionQuality(false,0);
            long dur=pressed?PostlainThemeTokens.pressDownDurationMs(mq):PostlainThemeTokens.pressUpDurationMs(mq);
            animate().cancel();
            animate().scaleX(pressed?.957f:1f).scaleY(pressed?.957f:1f)
                .setDuration(dur)
                .setInterpolator(PostlainThemeTokens.pressInterpolator())
                .setUpdateListener(a->Odyssey.this.invalidate())
                .start();
        }
        void fill(int color){p.setStyle(Paint.Style.FILL);p.setColor(color);}
        void stroke(int color,float width){p.setStyle(Paint.Style.STROKE);p.setStrokeCap(Paint.Cap.ROUND);p.setStrokeJoin(Paint.Join.ROUND);p.setStrokeWidth(width);p.setColor(color);}
        void panel(Canvas c,float inset,float radius,int bg,int edge){
            box.set(inset,inset,w-inset,h-inset);fill(bg);c.drawRoundRect(box,radius,radius,p);
            if(edge!=0){stroke(edge,Math.max(1,unit*.00135f));c.drawRoundRect(box,radius,radius,p);}
        }
        void text(Canvas c,String s,float x,float y,float room,float size,int color,Typeface font,boolean center){
            if(room<=1||s.isEmpty())return;
            ink.setTypeface(font);ink.setColor(color);ink.setTextAlign(center?Paint.Align.CENTER:Paint.Align.LEFT);
            ink.setTextSize(size);
            float length=ink.measureText(s);
            if(length>room)ink.setTextSize(Math.max(.81f*size,size*room/length));
            CharSequence shown=TextUtils.ellipsize(s,ink,room,TextUtils.TruncateAt.END);
            c.drawText(shown.toString(),x,y-(ink.ascent()+ink.descent())*.5f,ink);
        }
        void line(Canvas c,float x,float y,float a,float b){c.drawLine(x,y,a,b,p);}
        void icon(Canvas c,int id,float x,float y,float side,int color){
            c.save();c.translate(x-side/2,y-side/2);c.scale(side/24,side/24);
            stroke(color,1.8f);Path path=new Path();
            switch(id){
            case 7103:case 64:
                c.drawCircle(10,10,7,p);line(c,15,15,21,21);break;
            case 7105:case 31:
                for(int i=0;i<4;i++){float l=3+(i%2)*10,t=3+(i/2)*10;c.drawRoundRect(l,t,l+7,t+7,1.8f,1.8f,p);}break;
            case 73:
                c.drawCircle(12,12,7.7f,p);c.drawCircle(12,12,3,p);
                for(int i=0;i<8;i++){line(c,12,1.7f,12,4);c.rotate(45,12,12);}break;
            case 35:
                path.moveTo(3,17);path.cubicTo(8,13,2,4,12,3);path.cubicTo(22,4,16,13,21,17);path.close();c.drawPath(path,p);line(c,10,21,14,21);break;
            case 7403:case 22:case 6000:
                line(c,3,7,10,7);line(c,15,7,21,7);c.drawCircle(13,7,2.5f,p);
                line(c,3,17,7,17);line(c,12,17,21,17);c.drawCircle(9.5f,17,2.5f,p);break;
            case 7404:
                for(int i=0;i<5;i++)line(c,4+i*4,12-(i==2?9:i%2==0?3:6),4+i*4,12+(i==2?9:i%2==0?3:6));break;
            case 20:
                path.moveTo(2,5);path.lineTo(9,5);path.lineTo(12,8);path.lineTo(22,8);path.lineTo(22,20);path.lineTo(2,20);path.close();c.drawPath(path,p);break;
            case 70:case 80:
                c.drawRoundRect(6,1.8f,18,22,3,3,p);line(c,10,18,14,18);break;
            case 30:
                path.moveTo(2,17);path.lineTo(4,8);path.quadTo(5,5,8,6);path.lineTo(16,6);path.quadTo(19,5,20,8);path.lineTo(22,17);
                path.quadTo(22,22,17,16);path.lineTo(7,16);path.quadTo(2,22,2,17);c.drawPath(path,p);
                line(c,6,11,10,11);line(c,8,9,8,13);fill(color);c.drawCircle(15,12,1.15f,p);c.drawCircle(17.5f,9.7f,1.15f,p);break;
            case 7400:case 32:
                fill(color);path.moveTo(6,3);path.lineTo(21,12);path.lineTo(6,21);path.close();c.drawPath(path,p);break;
            case 7401:
                fill(color);for(int i=0;i<3;i++)c.drawCircle(4+8*i,12,2,p);break;
            case 7322:
                c.drawCircle(12,7,4,p);c.drawArc(4,14,20,26,180,180,false,p);break;
            case 7323:case 96:
                line(c,12,2,12,15);line(c,7,10,12,15);line(c,17,10,12,15);line(c,4,20,20,20);break;
            case 94:
                c.drawArc(3,3,21,21,-45,290,false,p);line(c,18,2,18,7);line(c,13,7,18,7);break;
            case 95:case 97:
                line(c,4,12,21,12);line(c,16,7,21,12);line(c,16,17,21,12);
                if(id==97){line(c,3,4,3,20);line(c,3,4,9,4);line(c,3,20,9,20);}
                else{line(c,3,6,11,6);line(c,3,18,11,18);}break;
            case 62:case 89:
                line(c,4,12,20,12);line(c,4,12,11,5);line(c,4,12,11,19);break;
            case 81:
                line(c,4,5,20,5);line(c,12,5,12,20);line(c,8,20,16,20);break;
            case 82:
                c.drawCircle(12,12,9,p);fill(color);c.drawArc(3,3,21,21,90,180,true,p);break;
            case 83:
                c.drawCircle(15,12,6,p);line(c,3,7,7,7);line(c,1,12,6,12);line(c,3,17,7,17);break;
            default:
                line(c,5,12,19,12);line(c,12,5,12,19);
            }
            c.restore();
        }
        void pair(Canvas c,int id,String title,float size,int color){
            float side=Math.min(h*.56f,size*1.38f), gap=size*.42f;
            ink.setTypeface(MEDIUM);ink.setTextSize(size);
            float room=Math.min(ink.measureText(title)+1,w*.93f-side-gap);
            if(room<size*1.5f){icon(c,id,w/2,h/2,side,color);return;}
            float left=(w-room-side-gap)/2;
            icon(c,id,left+side/2,h/2,side,color);
            text(c,title,left+side+gap,h/2,room,size,color,MEDIUM,false);
        }
        void app(Canvas c){
            boolean chosen=hero==key-7300;
            float inset=h*(chosen?.066f:.018f),rad=h*.23f;
            if(chosen)panel(c,h*.021f,rad+h*.042f,
                PostlainThemeTokens.withAlpha(WHITE,PostlainThemeTokens.BLOOM_ALPHA_SUBTLE),WHITE);
            panel(c,inset,rad,PostlainThemeTokens.SURFACE_TILE_FILL,0);
            Bitmap art=icons.get(key-7300);
            if(art==null){text(c,label,w/2,h/2,w*.79f,h*.17f,WHITE,MEDIUM,true);return;}
            Path path=new Path();path.addRoundRect(box,rad,rad,Path.Direction.CW);
            c.save();c.clipPath(path);fill(WHITE);c.drawBitmap(art,null,box,p);c.restore();
        }
        void render(Canvas c){
            float u=unit,x=w/2,y=h/2;
            float s=Math.min(.038f*u*scale,h*.62f),r=Math.min(.035f*u,h*.31f);
            String title=description();
            int edge=contrast?PostlainThemeTokens.SURFACE_GLASS_EDGE_CONTRAST:PostlainThemeTokens.SURFACE_GLASS_EDGE;
            int bg=contrast?0xff000000:PostlainThemeTokens.SURFACE_PANEL_FILL;
            if(page==1){
                if(key>=7300&&key<7304){app(c);return;}
                switch(key){
                case 10:
                    ink.setLetterSpacing(PostlainThemeTokens.LETTER_SPACING_BRAND);
                    text(c,"POSTLAIN",0,y,w,.041f*u,WHITE,BOLD,false);return;
                case 7410:case 7413:
                    fill(accent);c.drawRoundRect(0,y-u*.002f,u*.046f,y+u*.002f,2,2,p);
                    ink.setLetterSpacing(PostlainThemeTokens.LETTER_SPACING_KICKER);
                    text(c,title,u*.065f,y,w-u*.065f,.027f*u*scale,accent,MEDIUM,false);return;
                case 7411:
                    ink.setLetterSpacing(PostlainThemeTokens.LETTER_SPACING_HEADLINE);
                    text(c,title,0,y,w,Math.min(.119f,.109f*scale)*u,WHITE,BOLD,false);return;
                case 7412:
                    ink.setLetterSpacing(PostlainThemeTokens.LETTER_SPACING_BODY);
                    text(c,title,0,y,w,.026f*u*scale,muted(),REGULAR,false);return;
                case 7103:case 7105:case 73:case 20:case 31:
                    if(wide&&key!=20&&key!=31){
                        fill(PostlainThemeTokens.SURFACE_ICON_CIRCLE);c.drawCircle(x,y,h*.484f,p);
                        icon(c,key,x,y,u*.053f,WHITE);return;
                    }
                    if(!wide&&key!=7103){
                        icon(c,key==31?30:key,x,h*.32f,.071f*u,WHITE);
                        text(c,title,x,h*.766f,w,.032f*u*scale,muted(),MEDIUM,true);return;
                    }
                    panel(c,2,key==7103?y:r,bg,edge);
                    pair(c,key,title,s,WHITE);return;
                case 22:case 7404:case 35:case 7403:
                    pair(c,key,title,.035f*u*scale,WHITE);return;
                case 7400:case 70:case 7401:
                    boolean light=key==7400||key==70&&!wide;
                    panel(c,2,y,light?WHITE:bg,light?0:edge);
                    pair(c,key==70&&!wide?30:key==7400&&!nodes.containsKey(7300)?63:key,title,s*1.05f,light?DARK:WHITE);return;
                }
            }
            if(page==5){
                if(key>=100&&key<=102){
                    ink.setLetterSpacing(PostlainThemeTokens.LETTER_SPACING_SECTION);
                    text(c,title.toUpperCase(Locale.getDefault()),0,y,w,.028f*u*scale,accent,MEDIUM,false);return;
                }
                if(key>=80&&key<=83){
                    panel(c,2,r,bg,edge);
                    String[] parts=label.split(": ",2);
                    String value=parts.length==2?parts[1]:"";
                    icon(c,key,u*.065f,y,u*.055f,accent);
                    text(c,tr(parts[0]),u*.12f,y,w*(key<82?.55f:.74f)-u*.12f,s,WHITE,MEDIUM,false);
                    if(key<82){
                        text(c,value,w*.764f,y,w*.36f,s,accent,MEDIUM,true);
                        stroke(muted(),u*.003f);
                        line(c,w-u*.058f,y-u*.011f,w-u*.047f,y);
                        line(c,w-u*.058f,y+u*.011f,w-u*.047f,y);
                    }else{
                        boolean on="On".equalsIgnoreCase(value);
                        float right=w-u*.04f;
                        fill(on?accent:0xff58637a);
                        c.drawRoundRect(right-u*.123f,y-u*.035f,right,y+u*.035f,u*.035f,u*.035f,p);
                        fill(on?DARK:WHITE);c.drawCircle(right-u*(on?.035f:.088f),y,u*.027f,p);
                    }
                    return;
                }
                if(active&&key!=62&&key!=89){
                    panel(c,2,r,bg,edge);
                    int tint=key==97?0xffffafa9:accent;
                    if(wide){
                        icon(c,key,x,h*.345f,.06f*u,tint);
                        text(c,title,x,h*.718f,w*.94f,s*.922f,key==97?tint:WHITE,MEDIUM,true);
                    }else pair(c,key,title,s*.925f,key==97?tint:WHITE);
                    return;
                }
            }
            if(page==4&&key>=6000&&key<6006){
                panel(c,2,r,bg,edge);
                int code="Settings".equals(label)?73:"Search".equals(label)?7103:"Notifications".equals(label)?35:
                    "Technology".equals(label)?22:"Switch mode".equals(label)?(wide?70:30):63;
                icon(c,code,u*.066f,y,Math.min(.05f*u,h*.68f),accent);
                text(c,title,u*.13f,y,w-u*.21f,s,WHITE,MEDIUM,false);
                icon(c,95,w-.06f*u,y,.04f*u,muted());return;
            }
            if(page==2&&key>=1000&&key<2000){
                panel(c,3,r,bg,edge);
                icon(c,20,.06f*u,y,.047f*u,accent);
                text(c,title,u*.11f,y,w-.13f*u,s,WHITE,MEDIUM,false);return;
            }
            if(page==2&&key>=2000&&key<3000){
                panel(c,3,r,0x30ac506e,edge);
                stroke(0xffffb8ba,.004f*u);float a=.012f*u;
                line(c,x-a,y-a,x+a,y+a);line(c,x+a,y-a,x-a,y+a);return;
            }
            if(page==6&&key>=4000&&key<4005){
                String[] parts=label.split("   /   ",2);
                String system=parts.length==2?parts[0]:"";
                panel(c,2,.017f*u,0x90212c43,contrast?WHITE:0);
                icon(c,30,.056f*u,y,Math.min(.049f*u,h*.72f),accent);
                text(c,parts.length==2?parts[1]:title,.105f*u,y,w*.69f-.105f*u,s,WHITE,MEDIUM,false);
                text(c,system,w*.848f,y,.28f*w,Math.min(.029f*u*scale,h*.50f),accent,MEDIUM,true);return;
            }
            if(!active){
                boolean heading=key==90||key==60||key==160||key==180||key==190||key==200;
                if(heading)ink.setLetterSpacing(PostlainThemeTokens.LETTER_SPACING_HEADLINE);
                text(c,title,heading?0:x,y,w,heading?Math.min(.069f*u,h*.72f):s,heading?WHITE:muted(),heading?BOLD:REGULAR,!heading);
                return;
            }
            boolean main=key==32||key==63;
            panel(c,2,key==62?y:r,main?WHITE:bg,edge);
            if(key==62||key==89||main)pair(c,key,title,s,main?DARK:WHITE);
            else text(c,title,x,y,w*.94f,s,WHITE,MEDIUM,true);
        }
        @Override protected void onDraw(Canvas c){
            w=getWidth();h=getHeight();ink.setLetterSpacing(PostlainThemeTokens.LETTER_SPACING_BODY);render(c);
        }
    }
    Drawable mask(Drawable source,int side,boolean add){
        Bitmap b=Bitmap.createBitmap(side,side,Bitmap.Config.ARGB_8888);
        Canvas c=new Canvas(b);
        float r=side*.255f;
        Path clip=new Path();clip.addRoundRect(0,0,side,side,r,r,Path.Direction.CW);c.clipPath(clip);
        if(add){
            c.drawColor(0xff273450);
            Paint pen=new Paint(Paint.ANTI_ALIAS_FLAG);pen.setColor(WHITE);pen.setStrokeCap(Paint.Cap.ROUND);
            pen.setStrokeWidth(side*.047f);
            c.drawLine(side*.3f,side*.5f,side*.7f,side*.5f,pen);
            c.drawLine(side*.5f,side*.3f,side*.5f,side*.7f,pen);
        }else{
            Rect old=source.copyBounds();source.setBounds(0,0,side,side);source.draw(c);source.setBounds(old);
        }
        Drawable result=new android.graphics.drawable.BitmapDrawable(getResources(),b);
        result.setBounds(0,0,side,side);return result;
    }
}
