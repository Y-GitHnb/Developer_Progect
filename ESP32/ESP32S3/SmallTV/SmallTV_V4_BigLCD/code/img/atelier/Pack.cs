using System;
using System.IO;
using System.Text;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;

public class AtelierPack {
    static string dir, output;
    static void Font(BinaryWriter w,int slot,string name,int size,bool bold,string text,int cell) {
        var codes=new SortedSet<char>(text);
        int start=(int)w.BaseStream.Length;
        w.BaseStream.Position=4*slot;
        w.Write(start);
        w.BaseStream.Position=start;
        w.Write(codes.Count);
        w.Write(size+8);
        int ptr=start+8;
        w.BaseStream.SetLength(ptr+codes.Count*12);
        using(var family=new FontFamily(name))
        using(var img=new Bitmap(size*2+16,size*2+16,PixelFormat.Format32bppArgb))
        using(var g=Graphics.FromImage(img)){
            g.SmoothingMode=SmoothingMode.AntiAlias;
            var origin=new PointF(6,0);
            int style=bold?1:0;
            using(var zero=new GraphicsPath()) {
                zero.AddString("0",family,style,size,origin,StringFormat.GenericTypographic);
                var z=zero.GetBounds();
                foreach(char ch in codes) {
                    using(var path=new GraphicsPath()) {
                        path.AddString(ch.ToString(),family,style,size,origin,StringFormat.GenericTypographic);
                        var box=path.GetBounds();
                        int x=(int)Math.Floor(box.X),y=(int)Math.Floor(box.Y);
                        int width=(int)Math.Ceiling(box.Right)-x,height=(int)Math.Ceiling(box.Bottom)-y;
                        int adv=ch>=0x3000?size:Math.Max(3,width+1);
                        if (ch>='0' && ch<='9') adv=cell>0?cell:(int)Math.Round(size*0.60);
                        if (ch==' ') adv=(int)Math.Round(size*0.34);
                        int dy=0;
                        if(ch<128 && (Char.IsLetterOrDigit(ch) || ch=='.' || ch==',' || ch=='/' || ch=='%'))
                            dy=(int)Math.Round((y+height*0.5)-(z.Y+z.Height*0.5));
                        if(ch=='°')dy=-size/5;
                        int pos=(int)w.BaseStream.Length;
                        w.BaseStream.Position=ptr;
                        w.Write((ushort)ch);w.Write((byte)adv);w.Write((byte)width);
                        w.Write((byte)height);w.Write((sbyte)((adv-width)/2));
                        w.Write((sbyte)dy);w.Write((byte)0);w.Write(pos);
                        ptr+=12;
                        w.BaseStream.Position=pos;
                        g.Clear(Color.Black);g.FillPath(Brushes.White,path);
                        int v=0;
                        for(int i=0;i<width*height;i++){
                            int a=(img.GetPixel(x+i%width,y+i/width).R+8)/17;
                            if(i%2==0)v=a<<4;else w.Write((byte)(v|a));
                        }
                        if((height*width)%2==1)w.Write((byte)v);
                    }
                }
            }
        }
    }
    static void Fonts(){
        string all=File.ReadAllText(Path.Combine(dir,"glyphs.txt"),Encoding.UTF8);
        // Extra large type is limited to display headings. Body also covers the full weather character set.
        string ui="暂闭上检查天地一二三四五六日星期年月周秒设备配对屏幕亮度自动手模式选择我们的纪念心意卡片互灯光双机游戏未连接已在线网络正校时桌面小电视开关旋转按下确认单击返回钟抱想你了早安晚记得喝水亲班啦玫红海蓝蜜糖石头剪刀布摇骰子方出拳赢输平局发等待复送失败给信消息提示读保存服务有新挑战应再来分雨阴晴多云雪优良轻中严重空气质量室内温湿风向寻找热点用打置成功加入进本间准就绪竹影听荷塘鱼鲸跃际漫熊踏歌当前第键取换颜色调节收到还没长和猜默契大比拼距离倒计今状态休放假末愉快乐角形象男女生元旦春清明劳端午秋国庆步始停结束录/·°℃…–！：";
        string ascii="";
        for(int c=32;c<127;c++)ascii+=(char)c;
        const string num="0123456789";
        using(var w=new BinaryWriter(File.Create(Path.Combine(output,"uiFonts.bin")))){
            w.BaseStream.SetLength(12*4);
            Font(w,0,"Segoe UI",12,true,ascii,0);
            Font(w,1,"Microsoft YaHei",16,false,ascii+ui+all,0);
            Font(w,2,"Microsoft YaHei",20,true,ui+ascii,0);
            Font(w,3,"Microsoft YaHei",29,true,ui+ascii,0);
            Font(w,4,"Segoe UI Semibold",20,false,num+"-%.°C",0);
            Font(w,5,"Times New Roman",69,false,num,38);
            Font(w,6,"Segoe UI Semibold",69,false,num,39);
            Font(w,7,"Segoe UI Light",72,false,num,39);
            Font(w,8,"Bahnschrift",68,false,num,38);
            Font(w,9,"Trebuchet MS",65,true,num,38);
            Font(w,10,"Segoe UI Semibold",45,false,num+"%AB?",26);
            Font(w,11,"Times New Roman",46,false,num,24);
        }
    }
    static void Atlas(string file,int cols,int rows,int w,int h,int margin,bool alpha,params int[] slots){
        bool overlay=slots.Length!=0;
        if(overlay && slots.Length!=cols*rows)throw new ArgumentException(file);
        using(var src=new Bitmap(Path.Combine(dir,file+".png")))
        using(var writer=new BinaryWriter(overlay ? File.OpenWrite(Path.Combine(output,"scenes.bin")) : File.Create(Path.Combine(output,file+".bin"))))
        using(var target=new Bitmap(w,h))
        using(var g=Graphics.FromImage(target)){
            g.InterpolationMode=InterpolationMode.HighQualityBicubic;
            g.PixelOffsetMode=PixelOffsetMode.HighQuality;
            int cw=src.Width/cols,ch=src.Height/rows;
            for(int i=0;i<cols*rows;i++){
                int x=i%cols*cw, y=i/cols*ch;
                if(overlay)writer.BaseStream.Position=slots[i]*w*h*2;
                g.Clear(Color.Transparent);
                g.DrawImage(src,new Rectangle(0,0,w,h),x+margin,y+margin,cw-2*margin,ch-2*margin,GraphicsUnit.Pixel);
                for(int j=0;j<h;j++)for(int k=0;k<w;k++){
                    var p=target.GetPixel(k,j);
                    int rgb=(p.R>>3)<<11 | (p.G>>2)<<5 | (p.B>>3);
                    writer.Write((byte)(rgb>>8));writer.Write((byte)rgb);
                    if(alpha)writer.Write(p.A);
                }
            }
        }
    }
    // Native 240x320 panel artwork is packed in the landscape LVGL scan order.
    static void Photo(string name, string dest, bool native){
        using(var src=new Bitmap(Path.Combine(dir,name+".png")))
        using(var target=new Bitmap(320,240))
        using(var g=Graphics.FromImage(target))
        using(var writer=new BinaryWriter(File.Open(Path.Combine(output,dest+".bin"),
                                          native ? FileMode.Create : FileMode.Open))){
            if(native){
                if(src.Width!=240 || src.Height!=320)throw new InvalidDataException(name);
                src.RotateFlip(RotateFlipType.Rotate90FlipNone);
                // Read the native pixels directly. GDI+ display units can scale by DPI.
            }else{
                g.InterpolationMode=InterpolationMode.HighQualityBicubic;
                g.PixelOffsetMode=PixelOffsetMode.HighQuality;
                g.DrawImage(src,new Rectangle(0,0,320,240),0,0,src.Width,src.Height,GraphicsUnit.Pixel);
            }
            for(int y=0;y<240;y++)for(int x=0;x<320;x++){
                var p=(native ? src : target).GetPixel(x,y);
                int rgb=(p.R>>3)<<11 | (p.G>>2)<<5 | (p.B>>3);
                writer.Write((byte)(rgb>>8));writer.Write((byte)rgb);
            }
        }
    }
    public static void Run(string folder){
        dir=folder;output=Path.Combine(dir,"../../src/Display/assets");
        Fonts();
        Atlas("scenes",2,3,320,240,4,false);
        Photo("anniversary","scenes",false); // The first slot is Days.
        Atlas("arcade-sun",1,2,320,240,3,false,3,5); // Game, Light
        Photo("boot-240x320","boot",true);
        if(File.Exists(Path.Combine(dir,"symbols.png")))Atlas("symbols",3,3,92,92,0,true);
    }
}
