#import <Cocoa/Cocoa.h>
#import <CoreGraphics/CoreGraphics.h>
#include "snow.h"
#include "schedule.h"
#include <sys/file.h>
#include <fcntl.h>
@interface SnowPanel:NSPanel
@end
@implementation SnowPanel
-(BOOL)canBecomeKeyWindow{return breakEnd!=0;}
@end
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
    CGContextClearRect(ctx,self.bounds);if(playing||armed||breakEnd){CGContextSetRGBFillColor(ctx,.63,.8,.89,.025);CGContextFillRect(ctx,self.bounds);}
    CGContextDrawImage(ctx,self.bounds,image);CGImageRelease(image);CGContextRelease(frame);
    if(breakEnd){
        NSInteger left=MAX(0,(NSInteger)ceil(breakEnd-NSProcessInfo.processInfo.systemUptime));
        NSString *label=[NSString stringWithFormat:@"覆雪休息    %ld:%02ld",(long)left/60,(long)left%60];
        NSDictionary *style=@{NSFontAttributeName:[NSFont monospacedDigitSystemFontOfSize:24 weight:NSFontWeightMedium],NSForegroundColorAttributeName:[NSColor colorWithRed:.16 green:.28 blue:.34 alpha:1]};
        NSSize size=[label sizeWithAttributes:style];
        [label drawAtPoint:NSMakePoint((W-size.width)/2,(H-size.height)/2) withAttributes:style];
    }
}
-(NSPoint)point:(NSEvent*)e { NSPoint p=[self convertPoint:e.locationInWindow fromView:nil];return NSMakePoint(p.x,H-p.y); }
-(void)mouseDown:(NSEvent*)e {if(breakEnd)return;NSPoint p=[self point:e];beginRoll(p.x,p.y);}
-(void)mouseDragged:(NSEvent*)e {if(breakEnd)return;NSPoint p=[self point:e];roll(p.x,p.y);}
-(void)mouseUp:(NSEvent*)e {if(breakEnd)return;NSPoint p=[self point:e];finishRoll(p.x,p.y);self.window.ignoresMouseEvents=!playing;}
-(void)scrollWheel:(NSEvent*)e {
    if(breakEnd)swipeSnow(e.scrollingDeltaX*(e.hasPreciseScrollingDeltas?1:12));
}
-(BOOL)acceptsFirstMouse:(NSEvent*)e{return YES;}
@end
@interface Host:NSObject<NSApplicationDelegate,NSMenuDelegate>
@property(strong)NSPanel *panel;
@property(strong)NSStatusItem *item;
@property double last,expires;
@property double nextScan;
@property BOOL wasDown,resting;
@property(strong) id activity;
@property(strong) NSArray *trackedID;
@property int trackedNumber;
@property double movingUntil;
@end
@implementation Host
-(void)action:(NSMenuItem*)i {
    if(i.tag==19){startSnowBreak(NSProcessInfo.processInfo.systemUptime);return;}
    if(i.tag>=20){
        int minutes=breakChoices[i.tag-20];
        scheduleBreak(minutes,NSProcessInfo.processInfo.systemUptime);
        [NSUserDefaults.standardUserDefaults setInteger:minutes forKey:@"BreakInterval"];
        return;
    }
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
        if(i.tag>=20)i.state=(breakMinutes==breakChoices[i.tag-20]);
        else if(i.tag>=10&&i.tag<=12)i.state=(level==i.tag-10);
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
-(BOOL)trackRoof {
    if(roof.id<=0)return NO;
    if(self.trackedNumber!=roof.id){self.trackedNumber=roof.id;
        // Quartz expects raw CGWindowIDs in this array, not NSNumber objects.
        const void *value=(const void *)(uintptr_t)(uint32_t)roof.id;
        self.trackedID=CFBridgingRelease(CFArrayCreate(NULL,&value,1,NULL));
    }
    NSArray *result=CFBridgingRelease(CGWindowListCreateDescriptionFromArray((__bridge CFArrayRef)self.trackedID));
    NSDictionary *d=result.firstObject;CGRect r;
    if(![d[(id)kCGWindowIsOnscreen] boolValue]||!CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)d[(id)kCGWindowBounds],&r))return NO;
    roof.left=MAX(0,MIN(W,CGRectGetMinX(r)));roof.right=MAX(0,MIN(W,CGRectGetMaxX(r)));roof.y=r.origin.y;
    return YES;
}
-(void)tick:(NSTimer*)timer {
    NSScreen *s=NSScreen.screens.firstObject;if(!s)return;
    double now=NSProcessInfo.processInfo.systemUptime;
    BOOL down=(NSEvent.pressedMouseButtons&1)!=0;
    if(!down&&!self.wasDown&&now>=self.movingUntil&&now-self.last<.026)return;
    int w=s.frame.size.width,h=s.frame.size.height;
    if(w!=W||h!=H){free(pixels);pixels=calloc((size_t)w*h,4);seedSnow(w,h);[self.panel setFrame:s.frame display:NO];}
    ground.y=H-NSMinY(s.visibleFrame);advanceSchedule(now);
    if(playing&&now>self.expires&&!dragging){playing=0;self.panel.ignoresMouseEvents=YES;}
    NSPoint cursor=NSEvent.mouseLocation;float cy=H-cursor.y;
    breeze(cursor.x,cy,fmin(.08,now-self.last));
    armed=(NSEvent.modifierFlags&NSEventModifierFlagOption)&&nearSnow(cursor.x,cy);
    self.panel.ignoresMouseEvents=!(playing||armed||breakEnd);
    NSString *title=playing?(building<0?@"☃ 拖出底座":figures[building].parts==1?@"☃ 把雪球拖到底座上":@"☃ 把头部拖到身体上"):@"❄︎";
    if(![self.item.button.title isEqual:title])self.item.button.title=title;
    if(dragging||armed)self.expires=now+30;
    if(self.resting!=(breakEnd!=0)){
        self.resting=breakEnd!=0;self.panel.level=self.resting?NSScreenSaverWindowLevel:NSFloatingWindowLevel;
        if(self.resting)[self.panel makeKeyAndOrderFront:nil];else [self.panel resignKeyWindow];
    }
    if(down!=self.wasDown){
        if(down)self.activity=[NSProcessInfo.processInfo beginActivityWithOptions:NSActivityUserInitiatedAllowingIdleSystemSleep reason:@"跟随窗口边框"];
        else if(self.activity){[NSProcessInfo.processInfo endActivity:self.activity];self.activity=nil;}
        self.nextScan=0;self.wasDown=down;
    }
    int oldLeft=roof.left,oldRight=roof.right,oldY=roof.y;
    if(now>=self.nextScan){[self refreshRoof];self.nextScan=now+(down?.35:.12);}
    else if(roof.id>0&&![self trackRoof])self.nextScan=0;
    if(roof.left!=oldLeft||roof.right!=oldRight||roof.y!=oldY)self.movingUntil=now+.2;
    render(fmin(.08,now-self.last));if(breakEnd)coverWithSnow(now);self.last=now;[self.panel.contentView setNeedsDisplay:YES];
    if(down||now<self.movingUntil)[self.panel.contentView displayIfNeeded];
}
-(void)applicationDidFinishLaunching:(NSNotification*)note {
    scheduleBreak((int)[NSUserDefaults.standardUserDefaults integerForKey:@"BreakInterval"],NSProcessInfo.processInfo.systemUptime);
    self.panel=[[SnowPanel alloc]initWithContentRect:NSScreen.screens.firstObject.frame styleMask:NSWindowStyleMaskBorderless|NSWindowStyleMaskNonactivatingPanel backing:NSBackingStoreBuffered defer:NO];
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
    NSMenu *options=[NSMenu new],*rest=[NSMenu new];rest.delegate=self;
    for(int n=0;n<5;n++){
        NSString *title=n?[NSString stringWithFormat:@"每 %d 分钟休息 2 分钟",breakChoices[n]]:@"关闭";
        NSMenuItem *choice=[rest addItemWithTitle:title action:@selector(action:) keyEquivalent:@""];
        choice.tag=20+n;choice.target=self;
    }
    [rest addItem:NSMenuItem.separatorItem];
    NSMenuItem *once=[rest addItemWithTitle:@"立即体验一次（2 分钟）" action:@selector(action:) keyEquivalent:@""];
    once.tag=19;once.target=self;
    NSMenuItem *setting=[options addItemWithTitle:@"覆雪休息" action:nil keyEquivalent:@""];setting.submenu=rest;
    NSMenuItem *more=[[NSMenuItem alloc]initWithTitle:@"更多设置" action:nil keyEquivalent:@""];
    more.submenu=options;[m insertItem:more atIndex:m.numberOfItems-2];
    self.item.menu=m;[self tick:nil];NSTimer *t=[NSTimer timerWithTimeInterval:1.0/60 target:self selector:@selector(tick:) userInfo:nil repeats:YES];
    [NSRunLoop.mainRunLoop addTimer:t forMode:NSRunLoopCommonModes];
}
@end
int main(void){@autoreleasepool{NSString *lockPath=[NSTemporaryDirectory() stringByAppendingPathComponent:@"studio.snowdesk.desktop.lock"];
    int lock=open(lockPath.fileSystemRepresentation,O_CREAT|O_RDWR,0600);
    if(lock<0||flock(lock,LOCK_EX|LOCK_NB)!=0)return 0;
    NSApplication *app=NSApplication.sharedApplication;[app setActivationPolicy:NSApplicationActivationPolicyAccessory];Host *host=[Host new];app.delegate=host;[app run];(void)host;}}
