#include "Splash.h"
#include "ImageIO.h"
#include "ThemeData.h"
#include "Window.h"
#include "resources/TextureResource.h"
#include "components/NinePatchComponent.h"
#include <algorithm>
#include <SDL_events.h>
#include "BindingManager.h"

Splash::Splash(Window* window, const std::string image, bool fullScreenBackGround, IBindable* bindable) :
	mBackground(window),
	mText(window),
	mInactiveProgressbar(window),
	mActiveProgressbar(window)	
{
	mBackgroundColor = 0x000000FF;
	mRoundCorners = 0.01;
	mPercent = -1;

	bool useOldSplashLayout = OLD_SPLASH_LAYOUT;

	// Theme
	auto theme = std::make_shared<ThemeData>();

	std::string themeFilePath = fullScreenBackGround ? ":/splash.xml" : ":/gamesplash.xml";
	themeFilePath = ResourceManager::getInstance()->getResourcePath(themeFilePath);

	std::map<std::string, ThemeSet> themeSets = ThemeData::getThemeSets();
	auto themeset = themeSets.find(Settings::getInstance()->getString("ThemeSet"));
	if (themeset != themeSets.cend())
	{
		std::string path = themeset->second.path + (fullScreenBackGround ? "/splash.xml" : "/gamesplash.xml");
		if (Utils::FileSystem::exists(path))
			themeFilePath = path;
	}

	if (Utils::FileSystem::exists(themeFilePath))
	{
		std::map<std::string, std::string> sysData;

		try { theme->loadFile("splash", sysData, themeFilePath); }
		catch(...) { }
		
		useOldSplashLayout = false;
	}

	// Background image
	std::string imagePath = image;

	auto backGroundImageTheme = theme->getElement("splash", "background", "image");
	if (backGroundImageTheme && backGroundImageTheme->has("path"))
	{
		std::string tmp = backGroundImageTheme->get<std::string>("path");
		if (ResourceManager::getInstance()->fileExists(backGroundImageTheme->get<std::string>("path")) || tmp.find("{game:") != std::string::npos || tmp.find("{system:") != std::string::npos || tmp.find("{binding:") != std::string::npos)
			imagePath = tmp;
	}

	bool linearSmooth = false;
	if (backGroundImageTheme && backGroundImageTheme->has("linearSmooth"))
		linearSmooth = backGroundImageTheme->get<bool>("linearSmooth");
	
	if (fullScreenBackGround && !useOldSplashLayout)
	{
		mBackground.setOrigin(0.5, 0.5);
		mBackground.setPosition(Renderer::getScreenWidth() / 2, Renderer::getScreenHeight() / 2);

		if (backGroundImageTheme)
			mBackground.setMaxSize(Renderer::getScreenWidth(), Renderer::getScreenHeight());
		else
		{
			mBackground.setMinSize(Renderer::getScreenWidth(), Renderer::getScreenHeight());
			linearSmooth = true;
		}
	}
	else
	{
		mBackground.setOrigin(0.5, 0.5);
		mBackground.setPosition(Renderer::getScreenWidth() * 0.5f, Renderer::getScreenHeight()  * 0.42f);

		if (useOldSplashLayout)
		{
			mBackground.setMaxSize(Renderer::getScreenWidth() * 0.80f, Renderer::getScreenHeight() * 0.60f);
			mBackground.setRoundCorners(0.02);
		}
		else
		{
			mBackground.setMaxSize(Renderer::getScreenWidth() * 0.71f, Renderer::getScreenHeight() * 0.55f);
			mBackground.setRoundCorners(0.02);
		}
	}

	// Label
	auto font = Font::get(FONT_SIZE_MEDIUM);

	if (useOldSplashLayout)
		mText.setColor(0xFFFFFFD0);
	else
		mText.setColor(0xFFFFFFFF);

	mText.setHorizontalAlignment(ALIGN_CENTER);
	mText.setFont(font);

	if (fullScreenBackGround)
		mText.setPosition(0, Renderer::getScreenHeight() * 0.78f);
	else
		mText.setPosition(0, Renderer::getScreenHeight() * 0.835f);

	mText.setSize(Renderer::getScreenWidth(), font->getLetterHeight());

	Vector2f mProgressPosition;
	Vector2f mProgressSize;

	if (backGroundImageTheme)
		mBackground.applyTheme(theme, "splash", "background", ThemeFlags::ALL ^ (ThemeFlags::PATH));

	auto splashTheme = theme->getElement("splash", "splash", "splash");
	mExactImage = !fullScreenBackGround && splashTheme && splashTheme->has("exactImage") && splashTheme->get<bool>("exactImage");
	if (mExactImage)
	{
		if (splashTheme->has("frameColor"))
			mFrameColor = splashTheme->get<unsigned int>("frameColor");
		if (splashTheme->has("frameBorderColor"))
			mFrameBorderColor = splashTheme->get<unsigned int>("frameBorderColor");
		if (ResourceManager::getInstance()->fileExists(imagePath))
			placeExactImage(imagePath, backGroundImageTheme);
	}
	else if (ResourceManager::getInstance()->fileExists(imagePath))
	{
		auto maxSize = mBackground.getMaxSizeInfo();
		mTexture = TextureResource::get(imagePath, false, linearSmooth, true, false, false, &maxSize);
		mBackground.setImage(mTexture);

		if (!fullScreenBackGround)
			ResourceManager::getInstance()->removeReloadable(mTexture);
	}

	if (theme->getElement("splash", "label", "text"))
		mText.applyTheme(theme, "splash", "label", ThemeFlags::ALL ^ (ThemeFlags::TEXT));
	else if (fullScreenBackGround)
	{
		mText.setGlowColor(0x00000020);
		mText.setGlowSize(2);
		mText.setGlowOffset(1, 1);
	}

	// Splash background
	auto elem = theme->getElement("splash", "splash", "splash");
	if (elem && elem->has("backgroundColor"))
		mBackgroundColor = elem->get<unsigned int>("backgroundColor");

	// Progressbar
	float baseHeight = 0.036f;

	float w = Renderer::getScreenWidth() / 2.0f;
	float h = Renderer::getScreenHeight() * baseHeight;
	float x = Renderer::getScreenWidth() / 2.0f - w / 2.0f;
	float y = Renderer::getScreenHeight() - (Renderer::getScreenHeight() * 3 * baseHeight);

	auto blankTexture = TextureResource::get("", false, true, true, false, false);

	mInactiveProgressbar.setImage(blankTexture);
	mActiveProgressbar.setImage(blankTexture);

	mInactiveProgressbar.setPosition(x, y);
	mInactiveProgressbar.setSize(w, h);
	mInactiveProgressbar.setResize(w, h);
	mActiveProgressbar.setPosition(x, y);
	mActiveProgressbar.setSize(w, h);
	mActiveProgressbar.setResize(w, h);

	mInactiveProgressbar.setColorShift(0x6060607F);
	mInactiveProgressbar.setColorShiftEnd(0x9090907F);
	mInactiveProgressbar.setColorGradientHorizontal(true);

	elem = theme->getElement("splash", "progressbar", "image");
	if (elem)
	{
		mInactiveProgressbar.applyTheme(theme, "splash", "progressbar", ThemeFlags::ALL);
		mActiveProgressbar.applyTheme(theme, "splash", "progressbar", ThemeFlags::ALL);

		mRoundCorners = mInactiveProgressbar.getRoundCorners();
	}

	if (useOldSplashLayout)
	{
		mActiveProgressbar.setColorShift(0x006C9EFF);
		mActiveProgressbar.setColorShiftEnd(0x003E5CFF);
	}
	else
	{
		mActiveProgressbar.setColorShift(0xDF1010FF);
		mActiveProgressbar.setColorShiftEnd(0x4F0000FF);
	}

	mActiveProgressbar.setColorGradientHorizontal(true);

	elem = theme->getElement("splash", "progressbar:active", "image");
	if (elem)
		mActiveProgressbar.applyTheme(theme, "splash", "progressbar:active", ThemeFlags::ALL);

	mInactiveProgressbar.setRoundCorners(0);
	mActiveProgressbar.setRoundCorners(0);

	mExtras = ThemeData::makeExtras(theme, "splash", window, true);

	if (bindable != nullptr && !fullScreenBackGround)
	{
		mBackground.setExtraType(ExtraType::EXTRA); // Enable binding
		BindingManager::updateBindings(&mBackground, bindable);

		mText.setExtraType(ExtraType::EXTRA); // Enable binding
		BindingManager::updateBindings(&mText, bindable);
		
		for (auto extra : mExtras)
			BindingManager::updateBindings(extra, bindable);
	}

	// Canica's launch screen keeps its fonts and images where the menu reloads them: they are shared
	// with the menu, and the launch screen is closed before the menu lets go of the display
	if (!fullScreenBackGround && !mExactImage)
	{
		auto removeReloadable = [](GuiComponent* p)
		{
			if (p->isKindOf<TextComponent>())
				ResourceManager::getInstance()->removeReloadable(((TextComponent*)p)->getFont());

			if (p->isKindOf<ImageComponent>())
				ResourceManager::getInstance()->removeReloadable(((ImageComponent*)p)->getTexture());

			if (p->isKindOf<NinePatchComponent>())
				ResourceManager::getInstance()->removeReloadable(((NinePatchComponent*)p)->getTexture());
		};

		removeReloadable(&mText);
		removeReloadable(&mBackground);

		for (auto extra : mExtras)
		{			
			removeReloadable(extra);
			for (auto im : extra->enumerateExtraChildrens())
				removeReloadable(im);
		}
	}

	std::stable_sort(mExtras.begin(), mExtras.end(), [](GuiComponent* a, GuiComponent* b) { return b->getZIndex() > a->getZIndex(); });

	// Don't waste time in waiting for vsync
	SDL_GL_SetSwapInterval(0);
}

// A capture scaled by any other factor smears its scanlines and filters: it is shown at its own size, or
// at exactly a half (a third...) when it is larger than the screen, averaging the pixels it drops. It is
// framed at the centre the theme gives the background when it fits the room of the background's maxSize;
// otherwise it is centred on the screen without a frame.
void Splash::placeExactImage(const std::string& path, const ThemeData::ThemeElement* theme)
{
	const float sw = Renderer::getScreenWidth();
	const float sh = Renderer::getScreenHeight();

	Vector2f centre(sw / 2.0f, sh / 2.0f);
	Vector2f room(sw, sh);
	if (theme != nullptr && theme->has("pos"))
	{
		auto pos = theme->get<Vector2f>("pos");
		centre = Vector2f(pos.x() * sw, pos.y() * sh);
	}
	if (theme != nullptr && theme->has("maxSize"))
	{
		auto size = theme->get<Vector2f>("maxSize");
		room = Vector2f(size.x() * sw, size.y() * sh);
	}

	// The file's own size: textures larger than the screen are made smaller as they load
	unsigned int width = 0, height = 0;
	if (!ImageIO::loadImageSize(path, &width, &height) || width == 0 || height == 0)
		return;

	unsigned int divisor = 1;
	while (width > sw * divisor || height > sh * divisor)
		divisor++;

	const float w = (float)(width / divisor);
	const float h = (float)(height / divisor);

	// A texture of its own (the menu keeps this image too, made smaller for its cards), loaded at
	// the exact fraction when the file is larger than the screen
	MaxSizeInfo exact(w, h, false);
	mTexture = TextureResource::get(path, false, false, true, false, false, divisor > 1 ? &exact : nullptr, "canica-exact");
	if (mTexture == nullptr)
		return;
	mFramed = w <= room.x() && h <= room.y();
	if (!mFramed)
		centre = Vector2f(sw / 2.0f, sh / 2.0f);

	const float x = Math::round(centre.x() - w / 2.0f);
	const float y = Math::round(centre.y() - h / 2.0f);
	mBackground.setImage(mTexture);
	mBackground.setOrigin(0, 0);
	mBackground.setRoundCorners(0);
	mBackground.setResize(w, h);
	mBackground.setPosition(x, y);

	const float pad = Math::round(6.0f * sh / 480.0f);
	mFrame[0] = x - pad;
	mFrame[1] = y - pad;
	mFrame[2] = w + pad * 2;
	mFrame[3] = h + pad * 2;
}

Splash::~Splash()
{
	Renderer::setSwapInterval();

	for (auto extra : mExtras)
		delete extra;

	mExtras.clear();
}

void Splash::update(std::string text, float percent)
{
	mText.setText(text);
	mPercent = percent;
}

void Splash::render(float opacity, bool swapBuffers)
{
	if (opacity == 0)
		return;

	unsigned char alpha = (unsigned char)(opacity * 255);

	mText.setOpacity(alpha);

	Transform4x4f trans = Transform4x4f::Identity();
	Renderer::setMatrix(trans);
	Renderer::drawRect(0, 0, Renderer::getScreenWidth(), Renderer::getScreenHeight(), (mBackgroundColor & 0xFFFFFF00) | alpha);

	for (auto extra : mExtras)
		extra->setOpacity(alpha);

	for (auto extra : mExtras)
		if (extra->getZIndex() < 5)
			extra->render(trans);

	if (mFramed)
	{
		// The frame's border, then its fill one pixel inside
		auto faded = [alpha](unsigned int color) { return (color & 0xFFFFFF00) | (((color & 0xFF) * alpha) / 255); };
		const float radius = Math::round(10.0f * Renderer::getScreenHeight() / 480.0f);
		Renderer::drawRoundRect(mFrame[0], mFrame[1], mFrame[2], mFrame[3], radius, faded(mFrameBorderColor));
		Renderer::drawRoundRect(mFrame[0] + 1, mFrame[1] + 1, mFrame[2] - 2, mFrame[3] - 2, radius - 1, faded(mFrameColor));
	}

	mBackground.setOpacity(alpha);
	mBackground.render(trans);

	for (auto extra : mExtras)
		if (extra->getZIndex() >= 5 && extra->getZIndex() < 10)
			extra->render(trans);

	if (mPercent >= 0)
	{
		Renderer::setMatrix(trans);

		auto pos = mInactiveProgressbar.getPosition();
		auto sz = mInactiveProgressbar.getSize();

		mInactiveProgressbar.setOpacity(alpha);
		mActiveProgressbar.setOpacity(alpha);
		mActiveProgressbar.setSize(sz.x()  * mPercent, sz.y());

		float radius = Math::max(sz.x(), sz.y()) * mRoundCorners;

		if (radius > 1)
			Renderer::enableRoundCornerStencil(pos.x(), pos.y(), sz.x(), sz.y(), radius);

		mInactiveProgressbar.render(trans);
		mActiveProgressbar.render(trans);

		if (radius > 1)
			Renderer::disableStencil();
	}

	if (!mText.getText().empty())
	{
		// Ensure font is loaded
		auto font = mText.getFont();
		if (font != nullptr)
			font->reload();
		else
			Font::get(FONT_SIZE_MEDIUM)->reload();

		mText.render(trans);
	}

	for (auto extra : mExtras)
		if (extra->getZIndex() >= 10)
			extra->render(trans);

	if (swapBuffers)
	{
		Renderer::swapBuffers();

#if defined(_WIN32)
		// Avoid Window Freezing on Windows
		SDL_Event event;
		while (SDL_PollEvent(&event));
#endif
	}
}
