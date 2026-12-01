#pragma once

#include <openxr/openxr.h>
#include <algorithm>
#include <cmath>
#include <deque>

namespace xr_utils {

// Measurements are indexed by the time actually passed to xrLocateSpace.
// Predicted rendering queries must not be added as fresh input measurements.
class ControllerMotionHistory {
	struct MotionSample {
		XrTime time;
		XrPosef pose;
		XrSpaceLocationFlags locationFlags;
		XrSpaceVelocityFlags velocityFlags;
		XrVector3f linear;
		XrVector3f angular;
	};

	std::deque<MotionSample> samples;

	static bool Finite(const XrVector3f& value)
	{
		return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
	}

	static bool Normalize(XrQuaternionf& value)
	{
		double length = std::sqrt(double(value.x) * value.x + double(value.y) * value.y
		    + double(value.z) * value.z + double(value.w) * value.w);
		if (!std::isfinite(length) || length < 1e-10)
			return false;
		value.x = float(value.x / length);
		value.y = float(value.y / length);
		value.z = float(value.z / length);
		value.w = float(value.w / length);
		return true;
	}

	static XrVector3f Blend(const XrVector3f& a, const XrVector3f& b, double fraction)
	{
		return {
			float(a.x + (b.x - a.x) * fraction),
			float(a.y + (b.y - a.y) * fraction),
			float(a.z + (b.z - a.z) * fraction),
		};
	}

	static XrQuaternionf BlendRotation(XrQuaternionf a, XrQuaternionf b, double fraction)
	{
		double dot = double(a.x) * b.x + double(a.y) * b.y + double(a.z) * b.z + double(a.w) * b.w;
		if (dot < 0) {
			b = { -b.x, -b.y, -b.z, -b.w };
			dot = -dot;
		}
		double first = 1.0 - fraction;
		double second = fraction;
		if (dot < 0.9995) {
			double angle = std::acos(std::clamp(dot, -1.0, 1.0));
			double divisor = std::sin(angle);
			first = std::sin((1.0 - fraction) * angle) / divisor;
			second = std::sin(fraction * angle) / divisor;
		}
		XrQuaternionf result{
			float(first * a.x + second * b.x),
			float(first * a.y + second * b.y),
			float(first * a.z + second * b.z),
			float(first * a.w + second * b.w),
		};
		Normalize(result);
		return result;
	}

	static XrVector3f AngularVelocity(const XrQuaternionf& previous, const XrQuaternionf& current, double seconds)
	{
		// current * inverse(previous) gives rotation about axes of the base space.
		XrQuaternionf delta{
			current.x * previous.w - current.w * previous.x - current.y * previous.z + current.z * previous.y,
			current.y * previous.w - current.w * previous.y - current.z * previous.x + current.x * previous.z,
			current.z * previous.w - current.w * previous.z - current.x * previous.y + current.y * previous.x,
			current.w * previous.w + current.x * previous.x + current.y * previous.y + current.z * previous.z,
		};
		Normalize(delta);
		if (delta.w < 0)
			delta = { -delta.x, -delta.y, -delta.z, -delta.w };
		double magnitude = std::sqrt(double(delta.x) * delta.x + double(delta.y) * delta.y + double(delta.z) * delta.z);
		if (magnitude < 1e-10)
			return {};
		double scale = 2.0 * std::atan2(magnitude, double(delta.w)) / (magnitude * seconds);
		return { float(delta.x * scale), float(delta.y * scale), float(delta.z * scale) };
	}

	static void Copy(const MotionSample& sample, XrSpaceLocation& location, XrSpaceVelocity& velocity)
	{
		location.pose = sample.pose;
		location.locationFlags = sample.locationFlags;
		velocity.velocityFlags = sample.velocityFlags;
		velocity.linearVelocity = sample.linear;
		velocity.angularVelocity = sample.angular;
	}

public:
	void Clear()
	{
		samples.clear();
	}

	void Observe(XrTime time, const XrSpaceLocation& location, const XrSpaceVelocity& velocity)
	{
		if (time <= 0)
			return;
		if (!samples.empty() && time == samples.back().time)
			return;
		if (!samples.empty() && (time < samples.back().time || time - samples.back().time > 100000000))
			samples.clear();

		MotionSample sample{ time, location.pose, location.locationFlags, velocity.velocityFlags,
			velocity.linearVelocity, velocity.angularVelocity };
		if (!Finite(sample.pose.position)) {
			sample.locationFlags &= ~(XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_POSITION_TRACKED_BIT);
			sample.pose.position = {};
		}
		if (!Normalize(sample.pose.orientation)) {
			sample.locationFlags &= ~(XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT);
			sample.pose.orientation = { 0, 0, 0, 1 };
		}
		if (!(sample.locationFlags & (XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))) {
			Clear();
			return;
		}
		if (!Finite(sample.linear))
			sample.velocityFlags &= ~XR_SPACE_VELOCITY_LINEAR_VALID_BIT;
		if (!Finite(sample.angular))
			sample.velocityFlags &= ~XR_SPACE_VELOCITY_ANGULAR_VALID_BIT;

		if (!samples.empty() && time - samples.back().time >= 1000000) {
			const auto& previous = samples.back();
			double seconds = double(time - previous.time) * 1e-9;
			if (!(sample.velocityFlags & XR_SPACE_VELOCITY_LINEAR_VALID_BIT)
			    && (sample.locationFlags & previous.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT)) {
				sample.linear = {
					float((sample.pose.position.x - previous.pose.position.x) / seconds),
					float((sample.pose.position.y - previous.pose.position.y) / seconds),
					float((sample.pose.position.z - previous.pose.position.z) / seconds),
				};
				if (Finite(sample.linear))
					sample.velocityFlags |= XR_SPACE_VELOCITY_LINEAR_VALID_BIT;
			}
			if (!(sample.velocityFlags & XR_SPACE_VELOCITY_ANGULAR_VALID_BIT)
			    && (sample.locationFlags & previous.locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT)) {
				sample.angular = AngularVelocity(previous.pose.orientation, sample.pose.orientation, seconds);
				if (Finite(sample.angular))
					sample.velocityFlags |= XR_SPACE_VELOCITY_ANGULAR_VALID_BIT;
			}
		}
		if (!(sample.velocityFlags & XR_SPACE_VELOCITY_LINEAR_VALID_BIT))
			sample.linear = {};
		if (!(sample.velocityFlags & XR_SPACE_VELOCITY_ANGULAR_VALID_BIT))
			sample.angular = {};

		samples.push_back(sample);
		while (samples.size() > 64 || time - samples.front().time > 500000000)
			samples.pop_front();
	}

	bool Sample(XrTime time, XrSpaceLocation& location, XrSpaceVelocity& velocity) const
	{
		if (time <= 0 || samples.empty())
			return false;
		auto next = std::lower_bound(samples.begin(), samples.end(), time,
		    [](const MotionSample& sample, XrTime query) { return sample.time < query; });
		if (next != samples.end() && next->time == time) {
			Copy(*next, location, velocity);
			return true;
		}
		if (next == samples.begin()) {
			Copy(*next, location, velocity);
			return true;
		}
		if (next == samples.end()) {
			Copy(samples.back(), location, velocity);
			return true;
		}
		const auto& previous = *std::prev(next);
		double fraction = double(time - previous.time) / double(next->time - previous.time);
		location.locationFlags = previous.locationFlags & next->locationFlags;
		location.pose.position = Blend(previous.pose.position, next->pose.position, fraction);
		location.pose.orientation = BlendRotation(previous.pose.orientation, next->pose.orientation, fraction);
		velocity.velocityFlags = previous.velocityFlags & next->velocityFlags;
		velocity.linearVelocity = Blend(previous.linear, next->linear, fraction);
		velocity.angularVelocity = Blend(previous.angular, next->angular, fraction);
		return true;
	}

};

} // namespace xr_utils
