#import <Cocoa/Cocoa.h>
#import <CoreGraphics/CoreGraphics.h>
#include "snow.h"
static NSSet *onscreenIDs;
static int windowVisible(int wid){return [onscreenIDs containsObject:@(wid)];}
static int armed;
@interface Canvas:NSView
@end
@implementation Canvas
-(void)drawRect:(NSRect)dirty {
    if(!pixels)return;
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    CGContextRef frame=CGBitmapContextCreate(pixels,W,H,8,W*4,space,kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);
    CGColorSpaceRelease(space);
    CGImageRef image=CGBitmapContextCreateImage(frame);
    CGContextRef ctx=NSGraphicsContext.currentContext.CGContext;
    CGContextClearRect(ctx,self.bounds);if(playing||armed){CGContextSetRGBFillColor(ctx,.63,.8,.89,.025);CGContextFillRect(ctx,self.bounds);}
    CGContextDrawImage(ctx,self.bounds,image);CGImageRelease(image);CGContextRelease(frame);
}
-(NSPoint)point:(NSEvent*)e { NSPoint p=[self convertPoint:e.locationInWindow fromView:nil];return NSMakePoint(p.x,H-p.y); }
-(void)mouseDown:(NSEvent*)e {NSPoint p=[self point:e];beginRoll(p.x,p.y);}
-(void)mouseDragged:(NSEvent*)e {NSPoint p=[self point:e];roll(p.x,p.y);}
-(void)mouseUp:(NSEvent*)e {NSPoint p=[self point:e];finishRoll(p.x,p.y);self.window.ignoresMouseEvents=!playing;}
-(BOOL)acceptsFirstMouse:(NSEvent*)e{return YES;}
@end
@interface Host:NSObject<NSApplicationDelegate,NSMenuDelegate>
@property(strong)NSPanel *panel;
@property(strong)NSStatusItem *item;
@property double last,expires;
@property int frames;
@end
@implementation Host
-(void)action:(NSMenuItem*)i {
    switch(i.tag){
        case 1: playing=!playing;dragging=0;building=-1;self.expires=NSProcessInfo.processInfo.systemUptime+30;self.panel.ignoresMouseEvents=!playing;break;
        case 2: paused=!paused;break;
        case 3: lights=!lights;break;
        case 4: clearSnow();break;
        case 5: [NSApp terminate:nil];break;
        default: level=(int)i.tag-10;
    }
}
-(void)menuNeedsUpdate:(NSMenu*)menu {
    for(NSMenuItem *i in menu.itemArray){
        if(i.tag>=10)i.state=(level==i.tag-10);
        if(i.tag==1)i.title=playing?@"取消堆雪人":@"堆雪人…（连续拖放三个雪球）";
        if(i.tag==2)i.title=paused?@"继续下雪":@"暂停下雪";
        if(i.tag==3)i.state=lights;
    }
}
-(void)refreshRoof {
    NSArray *windows=CFBridgingRelease(CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly|kCGWindowListExcludeDesktopElements,kCGNullWindowID));
    NSMutableSet *ids=[NSMutableSet set];
    for(NSDictionary *d in windows)[ids addObject:d[(id)kCGWindowNumber]];
    onscreenIDs=ids;
    Ledge next={.id=-1};
    for(NSDictionary *d in windows){
        if([d[(id)kCGWindowLayer] intValue]!=0||[d[(id)kCGWindowAlpha] floatValue]<.1)continue;
        CGRect r;if(!CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)d[(id)kCGWindowBounds],&r))continue;
        if(r.size.width<140||r.size.height<80||CGRectGetMaxX(r)<0||r.origin.x>=W||r.origin.y<16||r.origin.y>=H)continue;
        next.left=fmax(0,r.origin.x);next.right=fmin(W,CGRectGetMaxX(r));next.y=r.origin.y;next.id=[d[(id)kCGWindowNumber] intValue];
        next.mass=3;break;
    }
    updateRoof(next,windowVisible);
}
-(void)tick:(NSTimer*)timer {
    NSScreen *s=NSScreen.screens.firstObject;if(!s)return;
    int w=s.frame.size.width,h=s.frame.size.height;
    if(w!=W||h!=H){free(pixels);pixels=calloc((size_t)w*h,4);seedSnow(w,h);[self.panel setFrame:s.frame display:NO];}
    ground.y=H-NSMinY(s.visibleFrame);double now=NSProcessInfo.processInfo.systemUptime;
    if(playing&&now>self.expires&&!dragging){playing=0;self.panel.ignoresMouseEvents=YES;}
    NSPoint cursor=NSEvent.mouseLocation;float cy=H-cursor.y;
    breeze(cursor.x,cy,fmin(.08,now-self.last));
    armed=(NSEvent.modifierFlags&NSEventModifierFlagOption)&&nearSnow(cursor.x,cy);
    self.panel.ignoresMouseEvents=!(playing||armed);
    NSString *title=playing?(building<0?@"☃ 拖出底座":figures[building].parts==1?@"☃ 把雪球拖到底座上":@"☃ 把头部拖到身体上"):@"❄︎";
    if(![self.item.button.title isEqual:title])self.item.button.title=title;
    if(dragging||armed)self.expires=now+30;
    if(self.frames++%4==0)[self refreshRoof];
    render(fmin(.08,now-self.last));self.last=now;[self.panel.contentView setNeedsDisplay:YES];
}
-(void)applicationDidFinishLaunching:(NSNotification*)note {
    self.panel=[[NSPanel alloc]initWithContentRect:NSScreen.screens.firstObject.frame styleMask:NSWindowStyleMaskBorderless|NSWindowStyleMaskNonactivatingPanel backing:NSBackingStoreBuffered defer:NO];
    self.panel.opaque=NO;self.panel.backgroundColor=NSColor.clearColor;self.panel.hasShadow=NO;self.panel.ignoresMouseEvents=YES;self.panel.hidesOnDeactivate=NO;
    self.panel.level=NSFloatingWindowLevel;self.panel.collectionBehavior=NSWindowCollectionBehaviorCanJoinAllSpaces|NSWindowCollectionBehaviorFullScreenAuxiliary|NSWindowCollectionBehaviorStationary;
    self.panel.contentView=[Canvas new];[self.panel orderFrontRegardless];
    self.item=[NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];self.item.button.toolTip=@"初雪桌面 Snowdesk";
    NSMenu *m=[NSMenu new];m.delegate=self;
    NSArray *names=@[@"初雪桌面  ·  Snowdesk",@"堆雪人…",@"暂停下雪",@"窗沿彩灯",@"清除积雪和雪人",@"小雪",@"中雪",@"大雪",@"退出初雪桌面"];
    int tags[]={0,1,2,3,4,10,11,12,5};
    for(int n=0;n<names.count;n++){
        if(n==1||n==5||n==8)[m addItem:NSMenuItem.separatorItem];
        NSMenuItem *i=[m addItemWithTitle:names[n] action:n?@selector(action:):nil keyEquivalent:@""];i.target=self;i.tag=tags[n];
    }
    self.item.menu=m;[self tick:nil];NSTimer *t=[NSTimer timerWithTimeInterval:1.0/30 target:self selector:@selector(tick:) userInfo:nil repeats:YES];
    [NSRunLoop.mainRunLoop addTimer:t forMode:NSRunLoopCommonModes];
}
@end
int main(void){@autoreleasepool{NSApplication *app=NSApplication.sharedApplication;[app setActivationPolicy:NSApplicationActivationPolicyAccessory];Host *host=[Host new];app.delegate=host;[app run];(void)host;}}
