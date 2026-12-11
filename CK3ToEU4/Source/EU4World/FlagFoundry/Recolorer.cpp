#include "Recolorer.h"
#include "Magick++.h"
#include "Warehouse.h"

Magick::Image EU4::Recolorer::craftPatternImage(const coloredImage& imageBlock)
{
	/*
	 * Recoloring patters is not easy as mucking about with individual pixels using fuzzy matches results in crap.
	 * We approach this through channels, the way CK3 does: starting from a fallback color it blends to color1 by the red channel,
	 * then to color2 by the green channel, then to color3 by the blue channel. All patterns have red at max, so color1 covers
	 * everything, yellow (green) gets color2 and white (blue) gets color3, and anti-aliased edges blend between them.
	 *
	 * Each blend is a layer of solid color with the channel as alpha, collapsed onto the opaque image below it.
	 *
	 * As a fallback we're using gray, for colors that are missing. Leaving it fully transparent is not possible as EU4 does
	 * not support transparency in its TGAs.
	 */

	// Create grey image for background.
	const auto geometry = Magick::Geometry(imageBlock.imageData.size().width(), imageBlock.imageData.size().height());
	auto workingImage = Magick::Image(geometry, Magick::ColorRGB(0.5, 0.5, 0.5));

	// We'll need the red, green and blue channels.
	auto redChannel = imageBlock.imageData;
	redChannel.channel(Magick::ChannelType::RedChannel);
	auto greenChannel = imageBlock.imageData;
	greenChannel.channel(Magick::ChannelType::GreenChannel);
	auto blueChannel = imageBlock.imageData;
	blueChannel.channel(Magick::ChannelType::BlueChannel);

	// Blend to each color by its channel, in order, onto the opaque image below. A missing color blends to gray.
	auto layer1 = Magick::Image(geometry, layerColor(imageBlock.color1)); // ex-red. We use red as alpha over color1
	layer1.composite(redChannel, "0x0", MagickCore::CopyAlphaCompositeOp);
	workingImage.composite(layer1, "0x0", MagickCore::OverCompositeOp);
	auto layer2 = Magick::Image(geometry, layerColor(imageBlock.color2)); // ex=yellow. We use green as alpha over color2
	layer2.composite(greenChannel, "0x0", MagickCore::CopyAlphaCompositeOp);
	workingImage.composite(layer2, "0x0", MagickCore::OverCompositeOp);
	auto layer3 = Magick::Image(geometry, layerColor(imageBlock.color3)); // ex-white. We use blue as alpha over color3
	layer3.composite(blueChannel, "0x0", MagickCore::CopyAlphaCompositeOp);
	workingImage.composite(layer3, "0x0", MagickCore::OverCompositeOp);

	return workingImage;
}

Magick::Image EU4::Recolorer::craftTextureImage(const coloredImage& imageBlock)
{
	/*
	 * Recoloring textures is similar to patterns but channel names are different. Unlike patterns, most textures
	 * are monochromatic with the blue channel serving as brightness mask - the darker blue the darker the resulting final
	 * composite should be, with neutral being b=127 and b=255 should make entire emblem texture white regardless of colors.
	 *
	 * As in CK3, the emblem starts as color1, blends to color2 by the green channel and to color3 by the red channel.
	 * Texture itself - the shape - is in fact stored in its alpha channel.
	 *
	 * Once we composite the layers we need to apply first the blue channel as brightness and then the original alpha channel
	 * to get the shape we need.
	 */
	const auto geometry = Magick::Geometry(imageBlock.imageData.size().width(), imageBlock.imageData.size().height());
	auto workingImage = Magick::Image(geometry, layerColor(imageBlock.color1)); // ex-blue127. A missing color is gray.

	// We'll need the green, red and alpha channels.
	auto greenChannel = imageBlock.imageData;
	greenChannel.channel(Magick::ChannelType::GreenChannel);
	auto redChannel = imageBlock.imageData;
	redChannel.channel(Magick::ChannelType::RedChannel);
	auto alphaChannel = imageBlock.imageData;
	alphaChannel.channel(Magick::ChannelType::AlphaChannel);

	// Blend to color2 and color3 by their channels. A missing color blends to gray.
	auto layer2 = Magick::Image(geometry, layerColor(imageBlock.color2)); // ex-greenish (g255b127). We use green as alpha over color2
	layer2.composite(greenChannel, "0x0", MagickCore::CopyAlphaCompositeOp);
	workingImage.composite(layer2, "0x0", MagickCore::OverCompositeOp);
	auto layer3 = Magick::Image(geometry, layerColor(imageBlock.color3)); // ex-magentaish (r255b127). We use red as alpha over color3
	layer3.composite(redChannel, "0x0", MagickCore::CopyAlphaCompositeOp);
	workingImage.composite(layer3, "0x0", MagickCore::OverCompositeOp);

	// Apply blue channel as brightness. CK3 overlays the colors onto the blue channel: below 127 blue darkens the colors,
	// above it lightens them toward white, and at 127 it leaves them be.
	using MagickCore::Quantum; // ImageMagick's QuantumScale and QuantumRange macros need it.
	auto brightnessSource = imageBlock.imageData;
	const auto width = geometry.width();
	const auto height = geometry.height();
	workingImage.modifyImage();
	Magick::Pixels workingView(workingImage);
	Magick::Pixels brightnessView(brightnessSource);
	auto* workingPixels = workingView.get(0, 0, width, height);
	const auto* brightnessPixels = brightnessView.getConst(0, 0, width, height);
	const auto workingChannels = MagickCore::GetPixelChannels(workingImage.constImage());
	const auto brightnessChannels = MagickCore::GetPixelChannels(brightnessSource.constImage());
	for (size_t pixel = 0; pixel < width * height; ++pixel)
	{
		const auto brightness = QuantumScale * MagickCore::GetPixelBlue(brightnessSource.constImage(), brightnessPixels);
		const auto red = overlay(brightness, QuantumScale * MagickCore::GetPixelRed(workingImage.constImage(), workingPixels));
		const auto green = overlay(brightness, QuantumScale * MagickCore::GetPixelGreen(workingImage.constImage(), workingPixels));
		const auto blue = overlay(brightness, QuantumScale * MagickCore::GetPixelBlue(workingImage.constImage(), workingPixels));
		MagickCore::SetPixelRed(workingImage.constImage(), MagickCore::ClampToQuantum(QuantumRange * red), workingPixels);
		MagickCore::SetPixelGreen(workingImage.constImage(), MagickCore::ClampToQuantum(QuantumRange * green), workingPixels);
		MagickCore::SetPixelBlue(workingImage.constImage(), MagickCore::ClampToQuantum(QuantumRange * blue), workingPixels);
		workingPixels += workingChannels;
		brightnessPixels += brightnessChannels;
	}
	workingView.sync();

	// Apply original alpha
	workingImage.composite(alphaChannel, "0x0", MagickCore::CopyAlphaCompositeOp);

	return workingImage;
}


double EU4::Recolorer::overlay(const double base, const double blend)
{
	// Photoshop's overlay, as in CK3's shaders.
	if (base < 0.5)
		return 2.0 * base * blend;
	return 1.0 - 2.0 * (1.0 - base) * (1.0 - blend);
}

Magick::ColorRGB EU4::Recolorer::layerColor(const std::optional<commonItems::Color>& color)
{
	if (!color)
		return Magick::ColorRGB(0.5, 0.5, 0.5);
	return Magick::ColorRGB(color->r() / 255.0, color->g() / 255.0, color->b() / 255.0);
}
