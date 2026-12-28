#include "paint.h"
#include <lvgl.h>
#include "catMotion.h"
#include "bed.h"
#include <cstring>

namespace Paint
{
Resources data{};
namespace
{
	lv_obj_t *sheet;
	int breath;
	uint8_t *pixels;
	lv_font_t fonts[Count]{};
	lv_img_dsc_t symbols[9]{};
	// Assets may start on odd flash addresses.
	uint32_t u32(const uint8_t *p)
	{
		uint32_t n;
		memcpy(&n,p,4);
		return n;
	}
	const uint8_t *glyph(const lv_font_t *font,uint32_t c)
	{
		const auto *p=static_cast<const uint8_t *>(font->dsc);
		int low=0, high=int(u32(p));
		while (low<high)
		{
			int mid=(low+high)/2;
			const auto *g=p+8+12*mid;
			unsigned code=g[0] | (g[1]<<8);
			if (code==c) return g;
			if (code<c) low=mid+1;
			else high=mid;
		}
		return nullptr;
	}
	bool describe(const lv_font_t *f,lv_font_glyph_dsc_t *d,uint32_t c,uint32_t)
	{
		auto *g=glyph(f,c);
		if (!g) return false;
		d->adv_w=g[2];
		d->box_w=g[3]; d->box_h=g[4];
		d->ofs_x=int8_t(g[5]);
		d->ofs_y=(f->line_height-g[4])/2-f->base_line-int8_t(g[6]);
		d->bpp=4;
		d->is_placeholder=false;
		return true;
	}
	const uint8_t *bitmap(const lv_font_t *f,uint32_t c)
	{
		auto *g=glyph(f,c);
		return g ? data.fonts+u32(g+8) : nullptr;
	}
}

int pulse(){return breath;}

void begin(void *buffer,Resources assets)
{
	data=assets;
	pixels=static_cast<uint8_t *>(buffer);
	lv_anim_t pulse;
	lv_anim_init(&pulse);
	lv_anim_set_var(&pulse,&breath);
	lv_anim_set_exec_cb(&pulse,[](void *,int32_t v){breath=v;});
	lv_anim_set_values(&pulse,0,255);
	lv_anim_set_time(&pulse,1300);
	lv_anim_set_playback_time(&pulse,1300);
	lv_anim_set_repeat_count(&pulse,LV_ANIM_REPEAT_INFINITE);
	lv_anim_set_path_cb(&pulse,lv_anim_path_ease_in_out);
	lv_anim_start(&pulse);
	// Share the current page buffer. Ui::invalidate submits only the changed
	// area; LVGL's canvas must not also schedule its own full-screen refresh.
	sheet=lv_canvas_create(lv_scr_act());
	lv_obj_add_flag(sheet,LV_OBJ_FLAG_HIDDEN);
	lv_canvas_set_buffer(sheet,pixels,320,240,LV_IMG_CF_TRUE_COLOR);
	for (int i=0;i<Count;i++)
	{
		auto &f=fonts[i];
		auto *p=data.fonts+u32(data.fonts+4*i);
		f.dsc=p;
		f.get_glyph_dsc=describe;
		f.get_glyph_bitmap=bitmap;
		f.line_height=u32(p+4);
		f.base_line=f.line_height/4;
		if (i!=Body) f.fallback=fonts+Body;
	}
	for (int i=0;i<9;i++)
	{
		auto &im=symbols[i];
		im.header.cf=LV_IMG_CF_TRUE_COLOR_ALPHA;
		im.header.w=im.header.h=92;
		im.data_size=92*92*3;
		im.data=data.symbols+im.data_size*i;
	}
}

void copyRegion(uint8_t *dst,int x,int y,int w,int h)
{
	for (int row=0;row<h;row++)
		memcpy(dst+2*row*w,pixels+2*((y+row)*320+x),2*w);
}
void image(const uint8_t *src,int x,int y,int w,int h,int stride)
{
	if (w==320 && stride==320) {
		memcpy(pixels+2*y*320,src,640*h);
		return;
	}
	for (int row=0;row<h;row++)
		memcpy(pixels+2*((y+row)*320+x),src+2*row*stride,2*w);
}
void sprite(const uint8_t *src,int x,int y,int w,int h,int scaleW,int opacity)
{
	if (!src || w <= 0 || h <= 0) return;
	lv_img_dsc_t im{};
	im.header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA;
	im.header.w = w;
	im.header.h = h;
	im.data_size = uint32_t(w) * uint32_t(h) * 3u;
	im.data = src;
	lv_draw_img_dsc_t d;
	lv_draw_img_dsc_init(&d);
	d.opa = opacity;
	if (scaleW > 0 && scaleW != w)
	{
		d.pivot = {0, 0};
		d.zoom = (scaleW * 256 + w / 2) / w;
	}
	lv_canvas_draw_img(sheet, x, y, &im, &d);
}
void bedOccupant(const uint8_t *poses,bool b,bool asleep,int light,bool blink)
{
	if(!poses)return;
	const Bed::Position at(b);
	const uint8_t *src=poses+(asleep || blink ? Bed::bytes:0);
	auto *canvas=reinterpret_cast<lv_color_t *>(pixels);
	const auto shade=lv_color_hex(light==2?0x21304a:0x553223);
	const int tint=light==2?76:light==1?30:5;
	// Align the duvet with the original mattress. Fade just the fabric,
	// leaving the hands, faces and sleeves as one illustrated silhouette.
	const int x0=blink?at.faceX()-at.x-6:0, y0=blink?at.faceY()-at.y-3:0;
	for(int y=y0;y<(blink?y0+7:Bed::size);++y){
		for(int x=x0;x<(blink?x0+12:Bed::size);++x){
			const auto *p=src+3*(Bed::size*y+x);
			if(!p[2])continue;
			const int alpha=y<30?p[2]:p[2]*(39-y)/10;
			lv_color_t c;
			memcpy(&c,p,2);
			// On the small RGB565 panel the rose case and coral pajamas
			// otherwise collapse into the same patch of colour.
			if(b && !asleep && !blink && y>=19 && y<=24){
				const int left=y==19?11:y>=23?10:9;
				const int right=y==19?13:y>=24?13:y>=22?15:14;
				if(x>=left && x<=right)c=lv_color_mix(lv_color_hex(0x4d2455),c,120);
			}
			c=lv_color_mix(shade,c,tint);
			auto &dest=canvas[320*(at.y+y)+at.x+x];
			dest=lv_color_mix(c,dest,alpha);
		}
	}
}
void runningCat(const uint8_t *src,int x,int floor,int facing,int phase,int speed,int crouch,int wag)
{
	CatMotion::Brush brush{reinterpret_cast<lv_color_t *>(pixels),x,floor,facing>0?1:-1};
	brush.draw(src,phase,speed,crouch,wag,facing<0?-facing:facing);
}

void catFrame(const uint8_t *src,int cx,int floor,int w,int h,bool right,int wag,int tilt,bool walkingArt)
{
	if(!src)return;
	for(int y=0;y<h;++y){
		const int row=y*58/h;
		const int sway=row<20?(20-row)*wag/20:0;
		const int lean=(58-row)*tilt/58;
		for(int x=0;x<w;++x){
			int col=(right?w-1-x:x)*58/w;
			if(col>38)col-=sway;
			if(unsigned(col)>=58)continue;
			// The atlas walking pose includes its own ball. The room has a
			// separate moving toy, so clip the baked-in ball below the paw.
			if(walkingArt && row>=46 && col<22){
				if(row<50 && col>=14){
					uint16_t fur=0;
					memcpy(&fur,src+3*(58*44+19),2);
					const int dx=cx-w/2+x+lean, dy=floor-h+y;
					if(unsigned(dx)<320 && unsigned(dy)<240)memcpy(pixels+2*(dy*320+dx),&fur,2);
				}
				continue;
			}
			const uint8_t *p=src+3*(58*row+col);
			if(!p[2])continue;
			const int dx=cx-w/2+x+lean;
			const int dy=floor-h+y;
			if(unsigned(dx)>=320 || unsigned(dy)>=240)continue;
			auto *dst=reinterpret_cast<lv_color_t *>(pixels)+320*dy+dx;
			lv_color_t color;
			memcpy(&color,p,2);
			*dst=p[2]==255?color:lv_color_mix(color,*dst,p[2]);
		}
	}
}

void symbol(int index,int cx,int cy,int size,int opacity)
{
	lv_draw_img_dsc_t d;
	lv_draw_img_dsc_init(&d);
	d.pivot={46,46};
	d.zoom=(size*256+46)/92;
	d.opa=opacity;
	lv_canvas_draw_img(sheet,cx-46,cy-46,&symbols[index],&d);
}
void box(int x,int y,int w,int h,int radius,Color color,int alpha)
{
	if (w<=0 || h<=0) return;
	lv_draw_rect_dsc_t d;
	lv_draw_rect_dsc_init(&d);
	d.bg_color=lv_color_hex(color);
	d.bg_opa=alpha;
	d.radius=radius;
	lv_canvas_draw_rect(sheet,x,y,w,h,&d);
}
void fade(int y,int h,Color color,int from,int to,bool horizontal,int width)
{
	const auto tint=lv_color_hex(color);
	const int span=horizontal?width:h;
	for (int i=0;i<span;i++)
	{
		int opa=from+(to-from)*i/(span-1);
		if (!opa) continue;
		auto *p=reinterpret_cast<lv_color_t *>(pixels)+320*y+(horizontal?i:320*i);
		for (int j=0;j<(horizontal?h:width);j++,p+=horizontal?320:1)
			*p=lv_color_mix(tint,*p,opa);
	}
}
void dot(int x,int y,int r,Color color,int alpha)
{
	box(x-r,y-r,2*r,2*r,r,color,alpha);
}
void line(int x,int y,int x2,int y2,int thick,Color color,int alpha)
{
	lv_draw_line_dsc_t d;
	lv_draw_line_dsc_init(&d);
	d.width=thick;
	d.round_start=d.round_end=1;
	d.color=lv_color_hex(color);
	d.opa=alpha;
	lv_point_t p[2]={{lv_coord_t(x),lv_coord_t(y)},{lv_coord_t(x2),lv_coord_t(y2)}};
	lv_canvas_draw_line(sheet,p,2,&d);
}
void arc(int x,int y,int r,int start,int end,int thickness,Color ink,int alpha)
{
	lv_draw_arc_dsc_t d;
	lv_draw_arc_dsc_init(&d);
	d.color=lv_color_hex(ink);
	d.width=thickness;
	d.opa=alpha;
	d.rounded=true;
	lv_canvas_draw_arc(sheet,x,y,r,start,end,&d);
}
int width(const char *s,Font f,int space)
{
	return lv_txt_get_width(s,strlen(s),fonts+f,space,LV_TEXT_FLAG_NONE);
}
int glyphWidth(const char *s,uint32_t bytes,Font f)
{
	return lv_txt_get_width(s,bytes,fonts+f,0,LV_TEXT_FLAG_NONE);
}
void text(const char *s,int x,int cy,Font f,Color ink,Align align,int space,int alpha)
{
	if (!s || !*s) return;
	lv_draw_label_dsc_t d;
	lv_draw_label_dsc_init(&d);
	d.font=fonts+f;
	d.letter_space=space;
	d.color=lv_color_hex(ink);
	d.opa=alpha;
	if (align!=Left) x-=width(s,f,space)/(align==Center?2:1);
	lv_canvas_draw_text(sheet,x,cy-d.font->line_height/2,400,&d,s);
}
void fit(const char *s,int x,int cy,int maxWidth,Font f,Color ink,Align align)
{
	if (f!=Body && width(s,f)>maxWidth) f=Label;
	if (width(s,f)>maxWidth) f=Body;
	if (width(s,f)<=maxWidth) return text(s,x,cy,f,ink,align);
	char tmp[112];
	size_t n=0;
	while (*s && n+5<sizeof(tmp))
	{
		size_t prev=n;
		do tmp[n++]=*s++; while ((*s&0xc0)==0x80 && n+2<sizeof(tmp));
		tmp[n]=0;
		if (width(tmp,f)>maxWidth-16) { n=prev; break; }
	}
	strcpy(tmp+n,"…");
	text(tmp,x,cy,f,ink,align);
}
void pager(int right,int cy,int selected,int count,Color ink,Color accent)
{
	int x=right-((count-1)*11+19);
	for(int i=0;i<count;i++)
	{
		bool here=i==selected;
		box(x,cy-2,here?19:4,4,2,here?accent:ink,here?255:130);
		x+=here?26:11;
	}
}
void star(int x,int y,int r,Color c,int a)
{
	// Fine glints taper down to one pixel at the tips.
	box(x,y-r,1,2*r+1,0,c,a);
	box(x-r,y,2*r+1,1,0,c,a);
	box(x-1,y-1,3,3,1,c,a);
	if(r>=6) {box(x-1,y-3,3,7,1,c,a/2);box(x-3,y-1,7,3,1,c,a/2);}
}
}
