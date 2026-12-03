// SPDX-License-Identifier: GPL-2.0-or-later
#include "Platform/macOS/NativeWindow.h"
#include "Platform/macOS/WindowCommands.h"
#include "Platform/macOS/ThemeDraw.h"
#include "Platform/macOS/ThemeFont.h"
#import <AppKit/AppKit.h>
#include <iostream>
#include <cmath>
#include <exception>
#include <string_view>
#include <fstream>
struct CloseDecision { bool Allow = false; int Requests = 0; };
bool ShouldClose(void *data) noexcept
{
	auto &decision = *static_cast<CloseDecision *>(data);
	++decision.Requests;
	return decision.Allow;
}
struct WindowEvents {
	TVTest::MacOS::NativeWindow *Window;
	int Resized = 0, WillClose = 0, Entered = 0, Exited = 0, Minimized = 0, Restored = 0;
	bool AccurateState = true;
	CGRect Pixels = CGRectNull;
};
void ObserveWindow(TVTest::MacOS::NativeWindow::Event type, void *data) noexcept
{
	auto &events = *static_cast<WindowEvents *>(data);
	using Event = TVTest::MacOS::NativeWindow::Event;
	if (type == Event::Resized) {
		++events.Resized;
		events.Pixels = events.Window->GetClientPixels();
	} else if (type == Event::WillClose) ++events.WillClose;
	else if (type == Event::EnteredFullScreen) { ++events.Entered; events.AccurateState &= events.Window->IsFullScreen(); }
	else if (type == Event::ExitedFullScreen) { ++events.Exited; events.AccurateState &= !events.Window->IsFullScreen(); }
	else if (type == Event::Miniaturized) { ++events.Minimized; events.AccurateState &= events.Window->IsMiniaturized(); }
	else if (type == Event::Deminiaturized) { ++events.Restored; events.AccurateState &= !events.Window->IsMiniaturized(); }
}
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
int RunWindowTests(int argc, char **argv, bool windowActions)
{
	TVTest::MacOS::NativeWindow window;
	std::error_code error;
	const auto font = TVTest::MacOS::CreateThemeFont(u"Arial", 18, 400, false, error);
	if (!font) return 1;
	PaintState paint{font};
	bool ok = !TVTest::MacOS::InvokeWindowCommand(window,CM_MINIMIZE) && !window.IsVisible() && !window.SetClientSize(CGSizeMake(10,10));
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
	WindowEvents events{&window};
	ok &= window.SetEventHandler(ObserveWindow, &events);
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
	ok &= events.Resized > 0 && CGRectEqualToRect(events.Pixels, resized);
	const int resizeCount = events.Resized;
	ok &= !window.SetClientSize(CGSizeMake(-1,20)) && !window.SetClientSize(CGSizeMake(NAN,20));
	ok &= !window.SetClientSize(CGSizeMake(1000000,1000000));
	ok &= CGRectEqualToRect(window.GetClientPixels(), resized) && events.Resized == resizeCount;
	ok &= window.SetEventHandler(nullptr,nullptr) && window.SetClientSize(CGSizeMake(641,360));
	ok &= events.Resized == resizeCount;
	ok &= window.SetEventHandler(ObserveWindow,&events) && window.SetClientSize(CGSizeMake(640,360));
	ok &= events.Resized > resizeCount && CGRectEqualToRect(events.Pixels,resized);
	ok &= window.CopyClientImage() == nullptr; // no borrowed paint handler yet
	ok &= window.Show() && window.IsVisible();
	ok &= !TVTest::MacOS::InvokeWindowCommand(window,CM_CLOSE)
		&& !TVTest::MacOS::InvokeWindowCommand(window,CM_EXIT)
		&& !TVTest::MacOS::InvokeWindowCommand(window,-1) && window.IsVisible();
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
	if (windowActions) {
		// Exercise menu commands in an active, key-window application context.
		// Show alone deliberately does not steal focus from another app.
		ok &= window.SetTitle(u"TVTest native window boundary");
		[nativeWindow makeKeyAndOrderFront:nil];
		if (@available(macOS 14.0, *)) [NSApp activate];
		else [NSApp activateIgnoringOtherApps:YES];
		const bool activated = WaitFor([&] { return NSApp.active && nativeWindow.keyWindow; });
		if (!activated) {
			std::cerr << "Native actions unverified: app cannot become active/key (for example, locked session)\n";
			window.Destroy();
			CFRelease(font);
			std::ofstream result(std::string(argv[1]) + ".result");
			result << (ok ? "SKIP" : "FAIL") << '\n';
			return result && ok ? 77 : 1;
		}
		const auto center = [NSNotificationCenter defaultCenter];
		// Observe completion rather than treating a style bit at animation
		// start, or an arbitrary sleep, as a successful transition.
		bool entered = false, exited = false;
		bool *enteredPtr = &entered, *exitedPtr = &exited;
		id enterObserver = [center addObserverForName:NSWindowDidEnterFullScreenNotification
			object:nativeWindow queue:nil usingBlock:^(NSNotification *) { *enteredPtr = true; }];
		id exitObserver = [center addObserverForName:NSWindowDidExitFullScreenNotification
			object:nativeWindow queue:nil usingBlock:^(NSNotification *) { *exitedPtr = true; }];
		const bool requestedFull = TVTest::MacOS::InvokeWindowCommand(window,CM_FULLSCREEN);
		const bool full = requestedFull && WaitFor([&] { return entered && window.IsFullScreen(); });
		if (!full) std::cerr << "Fullscreen request=" << requestedFull << " entered=" << entered
			<< " state=" << window.IsFullScreen() << " active=" << bool(NSApp.active)
			<< " key=" << bool(nativeWindow.keyWindow) << " standard=" << window.UsesStandardWindowManagement() << '\n';
		const bool exitFull = window.IsFullScreen() && TVTest::MacOS::InvokeWindowCommand(window,CM_FULLSCREEN) && WaitFor([&] { return exited && !window.IsFullScreen(); });
		[center removeObserver:enterObserver];
		[center removeObserver:exitObserver];
		bool minimized = false, restored = false;
		bool *minimizedPtr = &minimized, *restoredPtr = &restored;
		id miniObserver = [center addObserverForName:NSWindowDidMiniaturizeNotification
			object:nativeWindow queue:nil usingBlock:^(NSNotification *) { *minimizedPtr = true; }];
		id restoreObserver = [center addObserverForName:NSWindowDidDeminiaturizeNotification
			object:nativeWindow queue:nil usingBlock:^(NSNotification *) { *restoredPtr = true; }];
		const bool mini = TVTest::MacOS::InvokeWindowCommand(window,CM_MINIMIZE)
			&& WaitFor([&] { return minimized && window.IsMiniaturized(); });
		const bool restore = TVTest::MacOS::InvokeWindowCommand(window,CM_MINIMIZE)
			&& WaitFor([&] { return restored && !window.IsMiniaturized(); });
		[center removeObserver:miniObserver];
		[center removeObserver:restoreObserver];
		const auto beforeZoom = window.GetClientPixels();
		const bool zoom = TVTest::MacOS::InvokeWindowCommand(window,CM_MAXIMIZE) && WaitFor([&] {
			const auto current = window.GetClientPixels();
			return current.size.width != beforeZoom.size.width || current.size.height != beforeZoom.size.height;
		});
		const bool unzoom = TVTest::MacOS::InvokeWindowCommand(window,CM_MAXIMIZE) && WaitFor([&] {
			return CGSizeEqualToSize(window.GetClientPixels().size, beforeZoom.size);
		});

		std::cout << "Native actions: minimize=" << mini << " restore=" << restore
			<< " zoom=" << zoom << " unzoom=" << unzoom << " fullscreen=" << full << " exit=" << exitFull << '\n';
		ok &= mini && restore && zoom && unzoom && full && exitFull
			&& events.Entered == 1 && events.Exited == 1 && events.Minimized == 1 && events.Restored == 1 && events.AccurateState;
	}
	CloseDecision decision;
	ok &= window.SetCloseHandler(ShouldClose,&decision);
	ok &= window.RequestClose() && window.IsVisible() && events.WillClose == 0 && decision.Requests == 1;
	decision.Allow = true;
	ok &= window.RequestClose() && !window.IsVisible() && events.WillClose == 1 && decision.Requests == 2;
	const int closed = events.WillClose;
	window.Destroy();
	ok &= events.WillClose == closed && decision.Requests == 2;
	CFRelease(font);
	ok &= !window.IsVisible() && window.GetBackingScale() == 0 && CGRectIsNull(window.GetClientPixels());
	window.Destroy();
	if (!ok) std::cerr << "Native window lifetime/coordinates differ\n";
	if (windowActions && argc >= 2) {
		std::ofstream result(std::string(argv[1]) + ".result");
		result << (ok ? "PASS" : "FAIL") << '\n';
		if (!result) return 1;
	}
	return ok ? 0 : 1;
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
		const bool windowActions = argc == 3 && std::string_view(argv[2]) == "--window-actions";
		[NSApplication sharedApplication];
		[NSApp setActivationPolicy:windowActions ? NSApplicationActivationPolicyRegular : NSApplicationActivationPolicyAccessory];
		if (!windowActions) {
			[NSApp finishLaunching];
			return RunWindowTests(argc,argv,false);
		}
		// Run native action tests in the normal AppKit application lifecycle.
		// The timer permits main-queue completions during nested test event waits.
		int result = 1;
		int *resultPtr = &result;
		[NSTimer scheduledTimerWithTimeInterval:0 repeats:NO block:^(NSTimer *) {
			*resultPtr = RunWindowTests(argc,argv,true);
			[NSApp stop:nil];
			[NSApp postEvent:[NSEvent otherEventWithType:NSEventTypeApplicationDefined
				location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:0 context:nil
				subtype:0 data1:0 data2:0] atStart:NO];
		}];
		[NSApp run];
		return result;
	}
}
