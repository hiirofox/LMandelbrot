#pragma once

#include <JuceHeader.h>
#include <complex>

class LMandelbrotUI : public juce::Component
{
private:
	juce::Image cachedImage;
	double centerX = 0, centerY = 0;
	double viewWidth = 4.0;

	bool isDragging = false;
	juce::Point<int> startPoint;
	juce::Rectangle<int> selectionRect;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LMandelbrotUI)
public:
	LMandelbrotUI()
	{
		resetView();
	}

	void resetView()
	{
		centerX = -0.5;
		centerY = 0.0;
		viewWidth = 3.0;
		updateFractal();
	}

	void updateFractal()
	{
		const int w = std::max(1, getWidth());
		const int h = std::max(1, getHeight());

		if (cachedImage.getWidth() != w || cachedImage.getHeight() != h)
			cachedImage = juce::Image(juce::Image::RGB, w, h, false);

		juce::Image::BitmapData data(cachedImage, juce::Image::BitmapData::writeOnly);
		const double aspectRatio = (double)w / h;
		const double viewHeight = viewWidth / aspectRatio;

		for (int y = 0; y < h; ++y)
		{
			for (int x = 0; x < w; ++x)
			{
				double cr = centerX + (x / (double)w - 0.5) * viewWidth;
				double ci = centerY + (y / (double)h - 0.5) * viewHeight;

				double zr = 0, zi = 0;
				int iter = 0;
				const int maxIter = 256;

				while (zr * zr + zi * zi <= 16.0 && iter < maxIter) {
					double next_zr = zr * zr - zi * zi + cr;
					double next_zi = 2.0 * zr * zi + ci;
					zr = next_zr;
					zi = next_zi;
					iter++;
				}

				juce::Colour pixelColor;
				if (iter < maxIter) {
					double distSq = zr * zr + zi * zi;
					// 平滑着色
					double smoothIter = iter + 1.0 - std::log(std::log(std::sqrt(distSq))) / std::log(2.0);
					float hue = std::fmod(smoothIter * 0.02f, 1.0f); // 调小系数使渐变更柔和
					pixelColor = juce::Colour::fromHSV(hue, 0.8f, 1.0f, 1.0f);
				}
				else {
					pixelColor = juce::Colours::black;
				}
				data.setPixelColour(x, y, pixelColor);
			}
		}
		repaint();
	}

	void paint(juce::Graphics& g) override
	{
		g.drawImageAt(cachedImage, 0, 0);

		if (isDragging)
		{
			// 绘制 0x00ff00 (Green), 线宽 1
			g.setColour(juce::Colours::green);
			g.drawRect(selectionRect, 1);
		}
	}

	void resized() override
	{
		updateFractal();
	}

	void mouseDown(const juce::MouseEvent& e) override
	{
		if (e.mods.isLeftButtonDown())
		{
			startPoint = e.getPosition();
			isDragging = true;
			selectionRect = juce::Rectangle<int>(startPoint.x, startPoint.y, 0, 0);
		}
	}

	void mouseDrag(const juce::MouseEvent& e) override
	{
		if (isDragging)
		{
			// 核心修复：手动处理反向拖动，确保宽高永远为正
			int x = std::min(startPoint.x, e.x);
			int y = std::min(startPoint.y, e.y);
			int width = std::abs(e.x - startPoint.x);
			int height = std::abs(e.y - startPoint.y);

			selectionRect = juce::Rectangle<int>(x, y, width, height);
			repaint();
		}
	}

	void mouseUp(const juce::MouseEvent& e) override
	{
		if (isDragging)
		{
			isDragging = false;

			if (selectionRect.getWidth() > 5 && selectionRect.getHeight() > 5)
			{
				const double w = getWidth();
				const double h = getHeight();
				const double aspectRatio = w / h;
				const double viewHeight = viewWidth / aspectRatio;

				// 计算新中心点在复平面上的坐标
				double newCenterX = centerX + ((selectionRect.getCentreX() / w) - 0.5) * viewWidth;
				double newCenterY = centerY + ((selectionRect.getCentreY() / h) - 0.5) * viewHeight;

				// 按宽度比例缩放
				double scale = (double)selectionRect.getWidth() / w;

				viewWidth *= scale;
				centerX = newCenterX;
				centerY = newCenterY;

				updateFractal();
			}

			selectionRect = {};
			repaint();
		}
	}

};