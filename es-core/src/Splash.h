#pragma once

#include <string>
#include "components/ImageComponent.h"
#include "components/TextComponent.h"
#include "ThemeData.h"

class Window;
class TextureResource;

#if WIN32
#define DEFAULT_SPLASH_IMAGE ":/splash.svg"
#define OLD_SPLASH_LAYOUT true
#else
#define DEFAULT_SPLASH_IMAGE ":/logo.png"
#define OLD_SPLASH_LAYOUT false
#endif

class Splash
{
public:
	Splash(Window* window, const std::string image, bool fullScreenBackGround = true, IBindable* bindable = nullptr);
	~Splash();

	void update(std::string text, float percent = -1);
	void render(float opacity, bool swapBuffers = true);

private:
	ImageComponent  mBackground;
	TextComponent   mText;
	float			mPercent;

	ImageComponent  mInactiveProgressbar;
	ImageComponent  mActiveProgressbar;

	unsigned int	mBackgroundColor;
	float			mRoundCorners;

	std::shared_ptr<TextureResource> mTexture;

	// Canica: the capture pixel for pixel, framed when it fits the room the theme gives the background
	void placeExactImage(const std::string& path, const ThemeData::ThemeElement* theme);
	bool			mExactImage = false;
	bool			mFramed = false;
	float			mFrame[4] = { 0, 0, 0, 0 };
	unsigned int	mFrameColor = 0x000000FF;
	unsigned int	mFrameBorderColor = 0x000000FF;

	std::vector<GuiComponent*> mExtras;
} ;
