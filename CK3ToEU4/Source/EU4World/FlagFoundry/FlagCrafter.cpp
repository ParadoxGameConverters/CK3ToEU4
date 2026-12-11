#include "FlagCrafter.h"
#include "../../CK3World/CoatsOfArms/CoatOfArms.h"
#include "../../CK3World/CoatsOfArms/Emblem.h"
#include "../../CK3World/CoatsOfArms/EmblemInstance.h"
#include "../Country/Country.h"
#include "Magick++.h"
#include "OSCompatibilityLayer.h"
#include "Warehouse.h"
#include <algorithm>

/*
 * This class operates on image pairs. First of the two is a working image, one we slice and dice and copy stuff onto.
 * Second is the pristine pattern used to mask said stuff. We drag it around all the way from the warehouse to the forge
 * due to convenience of having it nearby and handy.
 */

Magick::Image EU4::FlagCrafter::craftFlagFromCoA(const CK3::CoatOfArms& coa) const
{
	// Probe for existing coa.
	if (coa.getID())
	{
		const auto probe = warehouse->getCoA(coa.getID());
		if (probe.first)
			return probe.second;
	}

	// Crafting time.	Get a background image.
	auto imagePair = warehouse->getPattern(coa);
	// Grab subcoats
	std::vector<std::pair<CK3::CoatOfArms, Magick::Image>> subs;
	for (const auto& sub: coa.getSubs())
	{
		auto subimage = craftFlagFromCoA(*sub);
		subs.emplace_back(std::pair(*sub, subimage));
	}

	// Get emblems.
	const auto coloredEmblems = warehouse->getColoredTextures(coa.getColoredEmblems());
	const auto texturedEmblems = warehouse->getTexturedTextures(coa.getTexturedEmblems());

	// CK3 draws the coat's own emblems first and the subs over them.
	imagePair = processEmblemsOnImage(imagePair, coloredEmblems);
	imagePair = processEmblemsOnImage(imagePair, texturedEmblems);
	imagePair = processSubsOnImage(imagePair, subs);

	if (coa.getID()) // subcoats won't have an ID.
		warehouse->storeCoA(coa.getID(), imagePair.first);

	return imagePair.first;
}

std::pair<Magick::Image, Magick::Image> EU4::FlagCrafter::processEmblemsOnImage(const std::pair<Magick::Image, Magick::Image>& imagePair,
	 const std::vector<std::pair<CK3::Emblem, Magick::Image>>& emblems) const
{
	if (emblems.empty())
		return imagePair;

	// Gather all instances of all emblems so we can draw them in depth order.
	std::vector<std::pair<CK3::EmblemInstance, size_t>> instances; // instance and the index of its emblem
	for (size_t index = 0; index < emblems.size(); ++index)
	{
		if (emblems[index].first.getInstances().empty())
		{
			// We need at least a nominal emblem instance.
			CK3::EmblemInstance emblemInstance;
			emblemInstance.defaultPosition();
			instances.emplace_back(emblemInstance, index);
		}
		else
		{
			for (const auto& instance: emblems[index].first.getInstances())
				instances.emplace_back(instance, index);
		}
	}
	sortInstancesByDepth(instances);

	auto workingImage = imagePair;

	// Run them all.
	for (const auto& [instance, index]: instances)
		workingImage = imposeEmblemInstanceOnImage(workingImage, instance, emblems[index].second, emblems[index].first.getMask());

	return workingImage;
}

std::pair<Magick::Image, Magick::Image> EU4::FlagCrafter::processSubsOnImage(const std::pair<Magick::Image, Magick::Image>& imagePair,
	 const std::vector<std::pair<CK3::CoatOfArms, Magick::Image>>& subs) const
{
	if (subs.empty())
		return imagePair;

	// Same as emblems, subs are drawn in depth order.
	std::vector<std::pair<CK3::EmblemInstance, size_t>> instances; // instance and the index of its sub
	for (size_t index = 0; index < subs.size(); ++index)
	{
		if (subs[index].first.getInstances().empty())
		{
			// We need at least a nominal emblem instance.
			CK3::EmblemInstance emblemInstance;
			emblemInstance.defaultOffset();
			instances.emplace_back(emblemInstance, index);
		}
		else
		{
			for (const auto& instance: subs[index].first.getInstances())
				instances.emplace_back(instance, index);
		}
	}
	sortInstancesByDepth(instances);

	auto workingImagePair = imagePair;

	// Run them all.
	for (const auto& [instance, index]: instances)
		workingImagePair = imposeEmblemInstanceOnImage(workingImagePair, instance, subs[index].second, std::vector<int>{});

	return workingImagePair;
}

void EU4::FlagCrafter::sortInstancesByDepth(std::vector<std::pair<CK3::EmblemInstance, size_t>>& instances)
{
	// CK3 draws instances back to front: higher depth is further back, default depth 0 is in front, and instances of equal depth
	// keep their order from the definition.
	std::ranges::stable_sort(instances, std::ranges::greater(), [](const auto& entry) {
		return entry.first.getDepth();
	});
}

std::pair<Magick::Image, Magick::Image> EU4::FlagCrafter::imposeEmblemInstanceOnImage(const std::pair<Magick::Image, Magick::Image>& imagePair,
	 const CK3::EmblemInstance& instance,
	 const Magick::Image& emblem,
	 const std::vector<int>& masks)
{
	auto workingImage = imagePair.first;

	const auto height = workingImage.baseRows();
	const auto width = workingImage.baseColumns();

	auto workingEmblem = emblem;

	// Check scale. Negative scale mirrors the emblem.
	std::optional<std::pair<double, double>> scale;
	if (!instance.getScale().empty())
	{
		if (instance.getScale().size() != 2)
		{
			Log(LogLevel::Warning) << "Invalid emblem instance scale command, array size: " << instance.getScale().size();
			return imagePair;
		}
		auto scaleX = instance.getScale()[0];
		auto scaleY = instance.getScale()[1];
		if (scaleX < 0)
		{
			scaleX = 0 - scaleX;
			workingEmblem.flop();
		}
		if (scaleY < 0)
		{
			scaleY = 0 - scaleY;
			workingEmblem.flip();
		}
		scale = std::pair(scaleX, scaleY);
	}

	// Rescale and rotate emblem. CK3 rotates the emblem's square first and stretches it only afterwards, so an emblem with uneven
	// scale gets sheared, not just turned. We shrink the emblem to a square of its larger side, rotate it, and then squash it
	// to its final proportions. With even scale this is the same as resizing and rotating.
	auto targetWidth = workingEmblem.size().width();
	auto targetHeight = workingEmblem.size().height();
	if (scale)
	{
		targetWidth = static_cast<size_t>(scale->first * static_cast<double>(width));
		targetHeight = static_cast<size_t>(scale->second * static_cast<double>(height));
	}
	if (targetWidth == 0 || targetHeight == 0)
		return imagePair; // Too small to see, and ImageMagick won't resize to nothing.
	if (instance.getRotation() != 0.0)
	{
		const auto side = std::max(targetWidth, targetHeight);
		if (workingEmblem.size().width() != side || workingEmblem.size().height() != side)
		{
			auto geometry = Magick::Geometry(side, side);
			geometry.aspect(true);
			workingEmblem.adaptiveResize(geometry);
		}
		workingEmblem.backgroundColor(Magick::Color("none"));
		workingEmblem.rotate(instance.getRotation());
		// Rotation grows the image's bounding box, and the squash must grow with it.
		targetWidth = static_cast<size_t>(static_cast<double>(workingEmblem.size().width()) * static_cast<double>(targetWidth) / static_cast<double>(side));
		targetHeight = static_cast<size_t>(static_cast<double>(workingEmblem.size().height()) * static_cast<double>(targetHeight) / static_cast<double>(side));
	}
	if (workingEmblem.size().width() != targetWidth || workingEmblem.size().height() != targetHeight)
	{
		auto geometry = Magick::Geometry(targetWidth, targetHeight);
		geometry.aspect(true);
		workingEmblem.adaptiveResize(geometry);
	}

	// Position and clip emblem
	if (!instance.getPosition().empty()) // We won't paste anything without a position - which should only happen on user error.
	{
		if (instance.getPosition().size() != 2)
		{
			Log(LogLevel::Warning) << "Invalid emblem instance position command, array size: " << instance.getPosition().size();
			return imagePair;
		}
		const auto targetX =
			 static_cast<ssize_t>(instance.getPosition()[0] * static_cast<double>(width) - static_cast<double>(workingEmblem.size().width()) / 2.0);
		const auto targetY =
			 static_cast<ssize_t>(instance.getPosition()[1] * static_cast<double>(height) - static_cast<double>(workingEmblem.size().height()) / 2.0);

		// Now it's time for a mask.
		if (std::ranges::any_of(masks, [](const auto mask) {
				 return mask >= 1 && mask <= 3;
			 }))
		{
			// Masks list the pattern colors (1, 2, 3) the emblem is allowed to show over. We put the emblem onto a faux transparent
			// layer, cut away whatever the mask doesn't allow, and paste the faux layer onto the horse.
			auto faux = Magick::Image(Magick::Geometry(workingImage.size().width(), workingImage.size().height()), Magick::Color("transparent"));
			faux.composite(workingEmblem, targetX, targetY, MagickCore::OverCompositeOp);
			applyPatternMask(faux, imagePair.second, masks);
			workingImage.composite(faux, "0x0", MagickCore::OverCompositeOp);
		}
		else
		{
			// No masks, straight clip.
			workingImage.composite(workingEmblem, targetX, targetY, MagickCore::OverCompositeOp);
		}
	}

	// Position sub
	if (!instance.getOffset().empty()) // We won't paste anything without a position - which should only happen on user error.
	{
		if (instance.getOffset().size() != 2)
		{
			Log(LogLevel::Warning) << "Invalid emblem instance offset command, array size: " << instance.getOffset().size();
			return imagePair;
		}
		const auto targetX = static_cast<ssize_t>(instance.getOffset()[0] * static_cast<double>(width));
		const auto targetY = static_cast<ssize_t>(instance.getOffset()[1] * static_cast<double>(height));
		workingImage.composite(workingEmblem, targetX, targetY, MagickCore::OverCompositeOp);
	}
	return std::pair(workingImage, imagePair.second);
}

void EU4::FlagCrafter::applyPatternMask(Magick::Image& layer, const Magick::Image& pattern, const std::vector<int>& masks)
{
	/*
	 * This is how CK3 masks emblems. All patterns have red at max, green marks color2 and blue marks color3 (white). So color1 is red
	 * minus green minus blue, color2 is green minus blue, and color3 is blue itself. The layer's alpha is multiplied by the sum
	 * of the colors listed in the mask, capped at 1.
	 */
	using MagickCore::Quantum; // ImageMagick's QuantumScale macro needs it.
	const auto useColor1 = std::ranges::find(masks, 1) != masks.end();
	const auto useColor2 = std::ranges::find(masks, 2) != masks.end();
	const auto useColor3 = std::ranges::find(masks, 3) != masks.end();

	const auto width = layer.size().width();
	const auto height = layer.size().height();
	auto maskSource = pattern;
	if (maskSource.size().width() != width || maskSource.size().height() != height)
	{
		auto geometry = Magick::Geometry(width, height);
		geometry.aspect(true);
		maskSource.resize(geometry);
	}

	layer.modifyImage();
	Magick::Pixels layerView(layer);
	Magick::Pixels maskView(maskSource);
	auto* layerPixels = layerView.get(0, 0, width, height);
	const auto* maskPixels = maskView.getConst(0, 0, width, height);
	const auto layerChannels = MagickCore::GetPixelChannels(layer.constImage());
	const auto maskChannels = MagickCore::GetPixelChannels(maskSource.constImage());

	for (size_t pixel = 0; pixel < width * height; ++pixel)
	{
		const auto red = QuantumScale * MagickCore::GetPixelRed(maskSource.constImage(), maskPixels);
		const auto green = QuantumScale * MagickCore::GetPixelGreen(maskSource.constImage(), maskPixels);
		const auto blue = QuantumScale * MagickCore::GetPixelBlue(maskSource.constImage(), maskPixels);

		auto visibility = 0.0;
		if (useColor1)
			visibility += std::clamp(red - green - blue, 0.0, 1.0);
		if (useColor2)
			visibility += std::clamp(green - blue, 0.0, 1.0);
		if (useColor3)
			visibility += blue;
		visibility = std::min(visibility, 1.0);

		const auto alpha = static_cast<double>(MagickCore::GetPixelAlpha(layer.constImage(), layerPixels));
		MagickCore::SetPixelAlpha(layer.constImage(), MagickCore::ClampToQuantum(alpha * visibility), layerPixels);

		layerPixels += layerChannels;
		maskPixels += maskChannels;
	}
	layerView.sync();
}
