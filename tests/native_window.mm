// SPDX-License-Identifier: GPL-2.0-or-later
#include "Platform/macOS/NativeWindow.h"
#include "Platform/macOS/ThemeDraw.h"
#include "Platform/macOS/ThemeFont.h"
#import <AppKit/AppKit.h>
#include <iostream>
#include <cmath>
#include <exception>
#include <string_view>
struct PaintState { CTFontRef Font; bool Called = false; std::exception_ptr Error; };
bool Paint(CGContextRef context, CGRect pixels, CGFloat scale, void *data) noexcept
{
	auto &state = *static_cast<PaintState *>(data);
	state.Called = true;
	try {
		const TVTest::Theme::SolidStyle back(TVTest::Theme::ThemeColor(32,32,32));
		const TVTest::Theme::ForegroundStyle fore(TVTest::Theme::FillStyle(TVTest::Theme::SolidStyle(TVTest::Theme::ThemeColor(240,240,240))));
		const bool background = TVTest::MacOS::DrawThemePixels(context, pixels, scale, back);
		const bool text = TVTest::MacOS::DrawThemeTextPixels(context, pixels, scale, fore, state.Font, u"Native drawing boundary");
		const bool top = TVTest::MacOS::DrawThemePixels(context, CGRectMake(0,0,pixels.size.width,4), scale,
			TVTest::Theme::SolidStyle(TVTest::Theme::ThemeColor(200,0,0)));
		const bool bottom = TVTest::MacOS::DrawThemePixels(context, CGRectMake(0,pixels.size.height-4,pixels.size.width,4), scale,
			TVTest::Theme::SolidStyle(TVTest::Theme::ThemeColor(0,0,200)));
		if (!background || !text) {
			const auto matrix = CGContextGetCTM(context);
			const auto device = CGContextConvertRectToDeviceSpace(context, CGRectMake(0,0,640,360));
			std::cerr << "Native paint: scale=" << scale << " CTM=" << matrix.a << ',' << matrix.b << ','
				<< matrix.c << ',' << matrix.d << ',' << matrix.tx << ',' << matrix.ty
				<< " rect=" << pixels.origin.x << ',' << pixels.origin.y << ',' << pixels.size.width << ',' << pixels.size.height
				<< " device=" << device.origin.x << ',' << device.origin.y << ',' << device.size.width << ',' << device.size.height << '\n';
		}
		return background && text && top && bottom;
	} catch (...) { state.Error = std::current_exception(); return false; }
}
// Test-only bounded event processing. Production actions never wait for animation.
template<typename Predicate>
bool WaitFor(Predicate Ready)
{
	NSDate *limit = [NSDate dateWithTimeIntervalSinceNow:5];
	while (!Ready() && limit.timeIntervalSinceNow > 0) {
		NSEvent *event = [NSApp nextEventMatchingMask:NSEventMaskAny
			untilDate:[NSDate dateWithTimeIntervalSinceNow:0.02]
			inMode:NSDefaultRunLoopMode dequeue:YES];
		if (event) [NSApp sendEvent:event];
		[NSApp updateWindows];
	}
	return Ready();
}
int main(int argc, char **argv)
{
	@autoreleasepool {
		const auto session = CGSessionCopyCurrentDictionary();
		if (!session || CGMainDisplayID() == kCGNullDirectDisplay) {
			if (session) CFRelease(session);
			std::cout << "No WindowServer session: native window remains unverified\n";
			return 77;
		}
		CFRelease(session);
		[NSApplication sharedApplication];
		[NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
		[NSApp finishLaunching];
		TVTest::MacOS::NativeWindow window;
		std::error_code error;
		const auto font = TVTest::MacOS::CreateThemeFont(u"Arial", 18, 400, false, error);
		if (!font) return 1;
		PaintState paint{font};
		bool ok = !window.IsVisible() && !window.SetClientSize(CGSizeMake(10,10));
		const char16_t malformed[] = {0xd800};
		ok &= !window.Create(CGSizeMake(320,180), {malformed,1});
		ok &= !window.Create(CGSizeMake(320,180), std::u16string_view(u"A\0B",3));
		ok &= window.Create(CGSizeMake(320,180), u"TVTest native window boundary");
		ok &= window.UsesStandardWindowManagement() && !window.IsMiniaturized() && !window.IsFullScreen();
		NSWindow *nativeWindow = nil;
		for (NSWindow *candidate in NSApp.windows)
			if ([candidate.title isEqualToString:@"TVTest native window boundary"]) nativeWindow = candidate;
		ok &= nativeWindow != nil && window.SetTitle(u"TVTest — 日本語 📺")
			&& [nativeWindow.title isEqualToString:@"TVTest — 日本語 📺"];
		ok &= !window.SetTitle({malformed,1}) && !window.SetTitle(std::u16string_view(u"A\0B",3))
			&& [nativeWindow.title isEqualToString:@"TVTest — 日本語 📺"];
		ok &= window.SetTitle(u"") && nativeWindow.title.length == 0 && window.UsesStandardWindowManagement();
		const auto scale = window.GetBackingScale();
		std::cout << "Native AppKit backing scale=" << scale << '\n';
		const auto rect = window.GetClientPixels();
		ok &= scale > 0 && rect.size.width == 320 * scale && rect.size.height == 180 * scale;
		// Point sizes may be fractional when they still land on backing pixels.
		const bool halfPixelAligned = std::fmod(320.5 * scale, 1.0) == 0;
		ok &= window.SetClientSize(CGSizeMake(320.5,180)) == halfPixelAligned;
		ok &= window.SetClientSize(CGSizeMake(640,360));
		const auto resized = window.GetClientPixels();
		ok &= resized.size.width == 640 * scale && resized.size.height == 360 * scale;
		ok &= !window.SetClientSize(CGSizeMake(-1,20)) && !window.SetClientSize(CGSizeMake(NAN,20));
		ok &= !window.SetClientSize(CGSizeMake(1000000,1000000));
		ok &= CGRectEqualToRect(window.GetClientPixels(), resized);
		ok &= window.CopyClientImage() == nullptr; // no borrowed paint handler yet
		ok &= window.Show() && window.IsVisible();
		const bool handlerSet = window.SetDrawHandler(Paint, &paint);
		const auto image = handlerSet ? window.CopyClientImage() : nullptr;
		const bool paintResult = image && CGImageGetWidth(image) == resized.size.width && CGImageGetHeight(image) == resized.size.height;
		if (image) {
			NSBitmapImageRep *rep = [[NSBitmapImageRep alloc] initWithCGImage:image];
			// Inspect stored components, not NSColor's display/calibrated-space
			// conversions, to verify the exact raster and its vertical orientation.
			NSUInteger top[4]{}, bottom[4]{};
			[rep getPixel:top atX:1 y:1];
			[rep getPixel:bottom atX:1 y:rep.pixelsHigh-2];
			if (argc >= 2) {
				NSData *data = [rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
				ok &= [data writeToFile:[NSString stringWithUTF8String:argv[1]] atomically:NO];
			}
			ok &= top[0] == 200 && top[1] == 0 && top[2] == 0 && top[3] == 255
				&& bottom[0] == 0 && bottom[1] == 0 && bottom[2] == 200 && bottom[3] == 255;
		}
		if (image) CGImageRelease(image);
		ok &= paintResult && paint.Called && !paint.Error;
		if (!paintResult) std::cerr << "Paint called=" << paint.Called << " exception=" << bool(paint.Error) << '\n';
		if (argc == 3 && std::string_view(argv[2]) == "--window-actions") {
			const bool mini = window.Miniaturize() && WaitFor([&] { return window.IsMiniaturized(); });
			const bool restore = window.Deminiaturize() && WaitFor([&] { return !window.IsMiniaturized(); });
			const auto beforeZoom = window.GetClientPixels();
			const bool zoom = window.Zoom() && WaitFor([&] {
				const auto current = window.GetClientPixels();
				return current.size.width != beforeZoom.size.width || current.size.height != beforeZoom.size.height;
			});
			const bool unzoom = window.Zoom() && WaitFor([&] {
				return CGSizeEqualToSize(window.GetClientPixels().size, beforeZoom.size);
			});
			// Observe completion rather than treating a style bit at animation
			// start, or an arbitrary sleep, as a successful transition.
			bool entered = false, exited = false;
			bool *enteredPtr = &entered, *exitedPtr = &exited;
			const auto center = [NSNotificationCenter defaultCenter];
			id enterObserver = [center addObserverForName:NSWindowDidEnterFullScreenNotification
				object:nil queue:nil usingBlock:^(NSNotification *) { *enteredPtr = true; }];
			id exitObserver = [center addObserverForName:NSWindowDidExitFullScreenNotification
				object:nil queue:nil usingBlock:^(NSNotification *) { *exitedPtr = true; }];
			const bool full = window.ToggleFullScreen() && WaitFor([&] { return entered && window.IsFullScreen(); });
			const bool exitFull = window.IsFullScreen() && window.ToggleFullScreen() && WaitFor([&] { return exited && !window.IsFullScreen(); });
			[center removeObserver:enterObserver];
			[center removeObserver:exitObserver];
			std::cout << "Native actions: minimize=" << mini << " restore=" << restore
				<< " zoom=" << zoom << " unzoom=" << unzoom << " fullscreen=" << full << " exit=" << exitFull << '\n';
			ok &= mini && restore && zoom && unzoom && full && exitFull;
		}
		ok &= window.RequestClose() && !window.IsVisible();
		window.Destroy();
		CFRelease(font);
		ok &= !window.IsVisible() && window.GetBackingScale() == 0 && CGRectIsNull(window.GetClientPixels());
		window.Destroy();
		if (!ok) std::cerr << "Native window lifetime/coordinates differ\n";
		return ok ? 0 : 1;
	}
}
