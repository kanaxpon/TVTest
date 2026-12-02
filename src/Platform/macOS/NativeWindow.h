// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef TVTEST_MACOS_NATIVE_WINDOW_H
#define TVTEST_MACOS_NATIVE_WINDOW_H
#include <CoreGraphics/CoreGraphics.h>
#include <memory>
#include <string_view>
namespace TVTest::MacOS
{
// AppKit OS boundary, not TVTest's main-window/controller implementation.
// Requires NSApplication and the GUI main thread. All calls/destruction must
// remain on that thread. Owns its window, provides a flipped content view.
// Current backing limits: 16384 pixels/axis, 64M pixels in the render buffer.
class NativeWindow
{
public:
	NativeWindow();
	~NativeWindow();
	NativeWindow(const NativeWindow &) = delete;
	NativeWindow &operator=(const NativeWindow &) = delete;
	enum class Event { Resized, BackingChanged, EnteredFullScreen, ExitedFullScreen, Miniaturized, Deminiaturized, WillClose };
	using EventHandler = void (*)(Event Type, void *Data) noexcept;
	// Borrowed until replaced/cleared or Destroy; synchronous on GUI main thread.
	// Destroy disarms callbacks before closing. Queries are
	// permitted; do not destroy/mutate/reenter from the handler. WillClose is
	// a pre-close notification, not an application quit/standby decision.
	bool SetEventHandler(EventHandler Handler, void *Data);
	using CloseHandler = bool (*)(void *Data) noexcept;
	// Standard windowShouldClose decision; borrowed until replaced/Destroy.
	// Default accepts. Caller retains application confirmation/standby policy.
	// No synchronous destruction/reentry from this handler.
	bool SetCloseHandler(CloseHandler Handler, void *Data);
	using DrawHandler = bool (*)(CGContextRef, CGRect PixelRect, CGFloat BackingScale, void *Data) noexcept;
	// Callback/data are borrowed until Destroy, GUI-thread only. Handler must
	// not throw or destroy/reenter the window. False remains observable.
	bool SetDrawHandler(DrawHandler Handler, void *Data);
	// Create-owned image of the content view through AppKit caching; no file I/O.
	// Returns null on failed paint or excessive capture size.
	CGImageRef CopyClientImage();
	bool Create(CGSize ClientSize, std::u16string_view Title);
	void Destroy();
	// Preserve TVTest title text in the standard native title bar.
	// Invalid UTF-16/NUL leaves the previous title unchanged; empty is valid.
	bool SetTitle(std::u16string_view Title);
	bool SetClientSize(CGSize Size);
	CGRect GetClientPixels() const;
	CGFloat GetBackingScale() const;
	bool Show();
	bool IsVisible() const;
	bool UsesStandardWindowManagement() const;
	// Request AppKit's standard actions, not custom geometry/state changes.
	// Animation/delegate decisions are asynchronous; true means dispatched.
	bool RequestClose();
	bool Miniaturize();
	bool Deminiaturize();
	bool Zoom();
	bool ToggleFullScreen();
	bool IsMiniaturized() const;
	bool IsFullScreen() const;
private:
	struct Impl;
	std::unique_ptr<Impl> m_Impl;
};
}
#endif
