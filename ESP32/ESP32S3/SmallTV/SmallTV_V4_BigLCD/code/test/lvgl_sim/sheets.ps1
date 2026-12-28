# Convert simulated RGB565 panel readback into a PNG contact sheet.
Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @"
using System.IO;
using System.Drawing;
public class Sheets {
 public static void Export(string name,int cols){
 var b=File.ReadAllBytes(".pio/"+name+".raw");
 int n=b.Length/153600;
 using(var bmp=new Bitmap(332*cols+12,252*((n+cols-1)/cols)+12)){
 using(var g=Graphics.FromImage(bmp))g.Clear(Color.FromArgb(22,29,41));
 int p=0;
 for(int i=0;i<n;i++)
 for(int y=0;y<240;y++)
 for(int x=0;x<320;x++){
 int c=(b[p]<<8)|b[p+1];p+=2;
 bmp.SetPixel(12+i%cols*332+x,12+i/cols*252+y,Color.FromArgb(255*(c>>11)/31,255*((c>>5)&63)/63,255*(c&31)/31));
 }
 bmp.Save(".pio/previews/"+name+".png",System.Drawing.Imaging.ImageFormat.Png);
 }
 }
}
"@
foreach($f in $args) { [Sheets]::Export($f,$(if($f -eq "couple"){2}else{3})) }
