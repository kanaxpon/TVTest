// SPDX-License-Identifier: GPL-2.0-or-later
#include "NativeWindow.h"
#import <AppKit/AppKit.h>
#include <cassert>
#include <cmath>
#include <limits>

@interface TVTestNativeContentView : NSView {
@public
	TVTest::MacOS::NativeWindow::DrawHandler Handler;
	void *HandlerData;
	bool PaintSucceeded;
	CGContextRef Buffer;
	size_t PixelWidth, PixelHeight;
}
@end
@implementation TVTestNativeContentView
- (BOOL)isFlipped { return YES; }
- (void)dealloc { if (Buffer) CGContextRelease(Buffer); }
- (void)drawRect:(NSRect)dirty {
	(void)dirty;
	PaintSucceeded = false;
	const CGFloat scale = self.window.backingScaleFactor;
	const auto width = self.bounds.size.width * scale;
	const auto height = self.bounds.size.height * scale;
	if (!Handler || !std::isfinite(width) || !std::isfinite(height) || width <= 0 || height <= 0
		|| width != std::trunc(width) || height != std::trunc(height)
		|| width > 16384 || height > 16384 || width * height > 64 * 1024 * 1024) return;
	const auto w = static_cast<size_t>(width), h = static_cast<size_t>(height);
	if (!Buffer || PixelWidth != w || PixelHeight != h) {
		if (Buffer) CGContextRelease(Buffer);
		const auto space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
		Buffer = space ? CGBitmapContextCreate(nullptr, w, h, 8, w * 4, space,
			static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedLast) | kCGBitmapByteOrder32Big) : nullptr;
		if (space) CGColorSpaceRelease(space);
		PixelWidth = w; PixelHeight = h;
	}
	if (!Buffer) return;
	// AppKit's implicit base transform differs from explicit bitmap CTMs.
	// Render on the same physical grid as shared pixel tests, then composite
	// into the native view. Reuse one bounded buffer; never alter shared style.
	CGContextSaveGState(Buffer);
	CGContextBeginPath(Buffer);
	CGContextSetTextMatrix(Buffer, CGAffineTransformIdentity);
	CGContextSetTextPosition(Buffer, 0, 0);
	CGContextClearRect(Buffer, CGRectMake(0,0,width,height));
	CGContextTranslateCTM(Buffer, 0, height);
	CGContextScaleCTM(Buffer, scale, -scale);
	PaintSucceeded = Handler(Buffer, CGRectMake(0,0,width,height), scale, HandlerData);
	CGContextRestoreGState(Buffer);
	if (!PaintSucceeded) return;
	const auto image = CGBitmapContextCreateImage(Buffer);
	if (!image) { PaintSucceeded = false; return; }
	const auto context = [NSGraphicsContext currentContext].CGContext;
	if (context) {
		CGContextSaveGState(context);
		CGContextTranslateCTM(context, 0, self.bounds.size.height);
		CGContextScaleCTM(context, 1, -1);
		CGContextDrawImage(context, NSRectToCGRect(self.bounds), image);
		CGContextRestoreGState(context);
	} else PaintSucceeded = false;
	CGImageRelease(image);
}
@end

// NSWindow.delegate is weak. Impl owns this adapter for the window lifetime.
@interface TVTestNativeWindowDelegate : NSObject <NSWindowDelegate> {
@public
	TVTest::MacOS::NativeWindow::EventHandler Handler;
	void *HandlerData;
	TVTest::MacOS::NativeWindow::CloseHandler Close;
	void *CloseData;
}
@end
@implementation TVTestNativeWindowDelegate
- (BOOL)windowShouldClose:(NSWindow *)sender {
	(void)sender;
	return !Close || Close(CloseData);
}
- (void)notify:(TVTest::MacOS::NativeWindow::Event)type {
	if (Handler) Handler(type, HandlerData);
}
- (void)windowDidResize:(NSNotification *)notification {
	(void)notification;
	[self notify:TVTest::MacOS::NativeWindow::Event::Resized];
}
- (void)windowDidChangeBackingProperties:(NSNotification *)notification {
	(void)notification;
	[self notify:TVTest::MacOS::NativeWindow::Event::BackingChanged];
}
- (void)windowDidEnterFullScreen:(NSNotification *)notification {
	(void)notification;
	[self notify:TVTest::MacOS::NativeWindow::Event::EnteredFullScreen];
}
- (void)windowDidExitFullScreen:(NSNotification *)notification {
	(void)notification;
	[self notify:TVTest::MacOS::NativeWindow::Event::ExitedFullScreen];
}
- (void)windowDidMiniaturize:(NSNotification *)notification {
	(void)notification;
	[self notify:TVTest::MacOS::NativeWindow::Event::Miniaturized];
}
- (void)windowDidDeminiaturize:(NSNotification *)notification {
	(void)notification;
	[self notify:TVTest::MacOS::NativeWindow::Event::Deminiaturized];
}
- (void)windowWillClose:(NSNotification *)notification {
	(void)notification;
	[self notify:TVTest::MacOS::NativeWindow::Event::WillClose];
}
@end
namespace TVTest::MacOS
{
struct NativeWindow::Impl {
	NSWindow *Window = nil;
	TVTestNativeWindowDelegate *Delegate = nil;
};
namespace {
bool ValidSize(CGSize Size, CGFloat scale)
{
	return std::isfinite(Size.width) && std::isfinite(Size.height) && Size.width > 0 && Size.height > 0
		&& scale > 0 && Size.width * scale == std::trunc(Size.width * scale)
		&& Size.height * scale == std::trunc(Size.height * scale)
		&& Size.width * scale <= 16384 && Size.height * scale <= 16384
		&& Size.width * Size.height * scale * scale <= 64 * 1024 * 1024;
}
NSString *MakeTitle(std::u16string_view Title)
{
	if (Title.size() > static_cast<std::size_t>((std::numeric_limits<CFIndex>::max)()))
		return nil;
	for (std::size_t i = 0; i < Title.size(); ++i) {
		const auto ch = Title[i];
		if (ch == 0) return nil;
		if (ch >= 0xd800 && ch <= 0xdbff) {
			if (++i == Title.size() || Title[i] < 0xdc00 || Title[i] > 0xdfff) return nil;
		} else if (ch >= 0xdc00 && ch <= 0xdfff) return nil;
	}
	return Title.empty() ? @"" : [[NSString alloc] initWithCharacters:reinterpret_cast<const unichar *>(Title.data()) length:Title.size()];
}
}
NativeWindow::NativeWindow() : m_Impl(std::make_unique<Impl>()) {}
NativeWindow::~NativeWindow() { Destroy(); }
bool NativeWindow::Create(CGSize Size, std::u16string_view Title)
{
	if (![NSThread isMainThread] || NSApp == nil || m_Impl->Window || !ValidSize(Size, [NSScreen mainScreen].backingScaleFactor))
		return false;
	NSString *title = MakeTitle(Title);
	if (!title) return false;
	NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect(100, 100, Size.width, Size.height)
		styleMask:(NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable)
		backing:NSBackingStoreBuffered defer:NO];
	if (!window) return false;
	window.releasedWhenClosed = NO;
	window.colorSpace = [NSColorSpace sRGBColorSpace];
	window.title = title;
	// Standard Traffic Lights and OS-managed Spaces/Mission Control. Do not
	// install Windows-style buttons or replace their target/action behavior.
	window.collectionBehavior = NSWindowCollectionBehaviorManaged | NSWindowCollectionBehaviorFullScreenPrimary;
	TVTestNativeContentView *view = [[TVTestNativeContentView alloc] initWithFrame:NSMakeRect(0, 0, Size.width, Size.height)];
	TVTestNativeWindowDelegate *delegate = [[TVTestNativeWindowDelegate alloc] init];
	if (!view || !delegate) { [window close]; return false; }
	window.contentView = view;
	m_Impl->Delegate = delegate;
	window.delegate = delegate;
	m_Impl->Window = window;
	return true;
}
void NativeWindow::Destroy()
{
	if (!m_Impl->Window) return;
	assert([NSThread isMainThread]);
	auto view = static_cast<TVTestNativeContentView *>(m_Impl->Window.contentView);
	view->Handler = nullptr;
	view->HandlerData = nullptr;
	m_Impl->Delegate->Handler = nullptr;
	m_Impl->Delegate->HandlerData = nullptr;
	m_Impl->Delegate->Close = nullptr;
	m_Impl->Delegate->CloseData = nullptr;
	m_Impl->Window.delegate = nil;
	[m_Impl->Window close];
	m_Impl->Window = nil;
	m_Impl->Delegate = nil;
}
bool NativeWindow::SetEventHandler(EventHandler Handler, void *Data)
{
	if (![NSThread isMainThread] || !m_Impl->Window) return false;
	m_Impl->Delegate->Handler = Handler;
	m_Impl->Delegate->HandlerData = Data;
	return true;
}
bool NativeWindow::SetCloseHandler(CloseHandler Handler, void *Data)
{
	if (![NSThread isMainThread] || !m_Impl->Window) return false;
	m_Impl->Delegate->Close = Handler;
	m_Impl->Delegate->CloseData = Data;
	return true;
}
bool NativeWindow::SetDrawHandler(DrawHandler Handler, void *Data)
{
	if (![NSThread isMainThread] || !m_Impl->Window) return false;
	auto view = static_cast<TVTestNativeContentView *>(m_Impl->Window.contentView);
	view->Handler = Handler;
	view->HandlerData = Data;
	view->PaintSucceeded = false;
	[view setNeedsDisplay:YES];
	return true;
}
CGImageRef NativeWindow::CopyClientImage()
{
	if (![NSThread isMainThread] || !m_Impl->Window) return nullptr;
	const auto pixels = GetClientPixels();
	if (CGRectIsNull(pixels) || pixels.size.width > 16384 || pixels.size.height > 16384
		|| pixels.size.width * pixels.size.height > 64 * 1024 * 1024)
		return nullptr;
	auto view = static_cast<TVTestNativeContentView *>(m_Impl->Window.contentView);
	view->PaintSucceeded = false;
	NSBitmapImageRep *image = [view bitmapImageRepForCachingDisplayInRect:view.bounds];
	if (!image) return nullptr;
	// Set the empty destination profile before drawing, rather than comparing
	// display-dependent device RGB samples as if they were sRGB.
	image = [image bitmapImageRepByRetaggingWithColorSpace:[NSColorSpace sRGBColorSpace]];
	if (!image) return nullptr;
	[view cacheDisplayInRect:view.bounds toBitmapImageRep:image];
	return view->PaintSucceeded && image.CGImage ? CGImageRetain(image.CGImage) : nullptr;
}

bool NativeWindow::SetTitle(std::u16string_view Title)
{
	if (![NSThread isMainThread] || !m_Impl->Window) return false;
	NSString *title = MakeTitle(Title);
	if (!title) return false;
	m_Impl->Window.title = title;
	return true;
}

bool NativeWindow::SetClientSize(CGSize Size)
{
	if (![NSThread isMainThread] || !m_Impl->Window || !ValidSize(Size, m_Impl->Window.backingScaleFactor)) return false;
	[m_Impl->Window setContentSize:NSMakeSize(Size.width, Size.height)];
	return true;
}
CGRect NativeWindow::GetClientPixels() const
{
	if (![NSThread isMainThread] || !m_Impl->Window) return CGRectNull;
	const auto size = m_Impl->Window.contentView.bounds.size;
	const auto scale = m_Impl->Window.backingScaleFactor;
	return CGRectMake(0, 0, size.width * scale, size.height * scale);
}
CGFloat NativeWindow::GetBackingScale() const
{
	return [NSThread isMainThread] && m_Impl->Window ? m_Impl->Window.backingScaleFactor : 0;
}
bool NativeWindow::Show()
{
	if (![NSThread isMainThread] || !m_Impl->Window) return false;
	[m_Impl->Window orderFront:nil];
	return true;
}
bool NativeWindow::IsVisible() const
{
	return [NSThread isMainThread] && m_Impl->Window && m_Impl->Window.visible;
}
bool NativeWindow::UsesStandardWindowManagement() const
{
	if (![NSThread isMainThread] || !m_Impl->Window) return false;
	const auto window = m_Impl->Window;
	const auto mask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
	if ((window.styleMask & mask) != mask || !(window.collectionBehavior & NSWindowCollectionBehaviorFullScreenPrimary)
		|| !(window.collectionBehavior & NSWindowCollectionBehaviorManaged)) return false;
	const auto close = [window standardWindowButton:NSWindowCloseButton];
	const auto mini = [window standardWindowButton:NSWindowMiniaturizeButton];
	const auto zoom = [window standardWindowButton:NSWindowZoomButton];
	return close && mini && zoom && [close isKindOfClass:[NSButton class]]
		&& [mini isKindOfClass:[NSButton class]] && [zoom isKindOfClass:[NSButton class]]
		&& close.frame.origin.x < mini.frame.origin.x && mini.frame.origin.x < zoom.frame.origin.x;
}
bool NativeWindow::RequestClose()
{
	if (![NSThread isMainThread] || !m_Impl->Window) return false;
	[m_Impl->Window performClose:nil];
	return true;
}
bool NativeWindow::Miniaturize()
{
	if (![NSThread isMainThread] || !m_Impl->Window) return false;
	[m_Impl->Window performMiniaturize:nil];
	return true;
}
bool NativeWindow::Deminiaturize()
{
	if (![NSThread isMainThread] || !m_Impl->Window) return false;
	[m_Impl->Window deminiaturize:nil];
	return true;
}
bool NativeWindow::Zoom()
{
	if (![NSThread isMainThread] || !m_Impl->Window) return false;
	[m_Impl->Window performZoom:nil];
	return true;
}
bool NativeWindow::ToggleFullScreen()
{
	if (![NSThread isMainThread] || !m_Impl->Window) return false;
	[m_Impl->Window toggleFullScreen:nil];
	return true;
}
bool NativeWindow::IsMiniaturized() const
{
	return [NSThread isMainThread] && m_Impl->Window && m_Impl->Window.miniaturized;
}
bool NativeWindow::IsFullScreen() const
{
	return [NSThread isMainThread] && m_Impl->Window && (m_Impl->Window.styleMask & NSWindowStyleMaskFullScreen);
}

}
