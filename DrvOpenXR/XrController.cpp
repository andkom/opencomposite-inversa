#include "XrController.h"

// HACK: grab the pose from BaseInput
#include "../OpenOVR/Misc/xrmoreutils.h"
#include "../OpenOVR/Reimpl/BaseInput.h"
#include "generated/static_bases.gen.h"
#include "../OpenOVR/Misc/XrTimeMath.h"

XrController::XrController(XrController::XrControllerType type, const InteractionProfile& profile)
    : type(type), profile(profile)
{
	InitialiseDevice(GetHand() + 1);
}

#define TRY_PROFILE_PROP(type)                                                \
	do {                                                                      \
		std::optional<type> ret = profile.GetProperty<type>(prop, GetHand()); \
		if (ret.has_value())                                                  \
			return *ret;                                                      \
	} while (0)

// properties
bool XrController::GetBoolTrackedDeviceProperty(vr::ETrackedDeviceProperty prop, vr::ETrackedPropertyError* pErrorL)
{
	if (pErrorL)
		*pErrorL = vr::TrackedProp_Success;

	TRY_PROFILE_PROP(bool);

	switch (prop) {
	case vr::Prop_DeviceProvidesBatteryStatus_Bool:
		return true;
	default:
		return XrTrackedDevice::GetBoolTrackedDeviceProperty(prop, pErrorL);
	}
}

int32_t XrController::GetInt32TrackedDeviceProperty(vr::ETrackedDeviceProperty prop, vr::ETrackedPropertyError* pErrorL)
{
	if (pErrorL)
		*pErrorL = vr::TrackedProp_Success;

	TRY_PROFILE_PROP(int32_t);

	// Continue to pretend to be a CV1
	// Don't apply the inputs to the tracking object
	if (type == XCT_LEFT || type == XCT_RIGHT) {
		switch (prop) {
		case vr::Prop_Axis0Type_Int32:
			// TODO find out which of these SteamVR returns and do likewise
			// return vr::k_eControllerAxis_TrackPad;
			return vr::k_eControllerAxis_Joystick;

		case vr::Prop_Axis1Type_Int32:
		case vr::Prop_Axis2Type_Int32:
			return vr::k_eControllerAxis_Trigger;

		case vr::Prop_Axis3Type_Int32:
		case vr::Prop_Axis4Type_Int32:
			return vr::k_eControllerAxis_None;

		default:
			break;
		}
	}

	return XrTrackedDevice::GetInt32TrackedDeviceProperty(prop, pErrorL);
}

uint64_t XrController::GetUint64TrackedDeviceProperty(vr::ETrackedDeviceProperty prop, vr::ETrackedPropertyError* pErrorL)
{
	if (pErrorL)
		*pErrorL = vr::TrackedProp_Success;

	TRY_PROFILE_PROP(uint64_t);

	// This is for the old input system, which we don't initially need
	if (prop == vr::Prop_SupportedButtons_Uint64) {
		// Just assume we're an Oculus Touch-style controller and enable all the buttons.
		uint64_t supported = 0;
		supported |= vr::ButtonMaskFromId(vr::k_EButton_System);
		supported |= vr::ButtonMaskFromId(vr::k_EButton_ApplicationMenu);
		supported |= vr::ButtonMaskFromId(vr::k_EButton_Grip);
		supported |= vr::ButtonMaskFromId(vr::k_EButton_Axis2);
		supported |= vr::ButtonMaskFromId(vr::k_EButton_DPad_Left);
		supported |= vr::ButtonMaskFromId(vr::k_EButton_DPad_Up);
		supported |= vr::ButtonMaskFromId(vr::k_EButton_DPad_Down);
		supported |= vr::ButtonMaskFromId(vr::k_EButton_DPad_Right);
		supported |= vr::ButtonMaskFromId(vr::k_EButton_A);
		supported |= vr::ButtonMaskFromId(vr::k_EButton_SteamVR_Touchpad);
		supported |= vr::ButtonMaskFromId(vr::k_EButton_SteamVR_Trigger);
		return supported;
	}

	return XrTrackedDevice::GetUint64TrackedDeviceProperty(prop, pErrorL);
}

uint32_t XrController::GetStringTrackedDeviceProperty(vr::ETrackedDeviceProperty prop,
    char* value, uint32_t bufferSize, vr::ETrackedPropertyError* pErrorL)
{

	if (pErrorL)
		*pErrorL = vr::TrackedProp_Success;

	std::optional<std::string> ret = profile.GetProperty<std::string>(prop, GetHand());
	if (ret.has_value()) {
		if (value != NULL && bufferSize > 0) {
			strcpy_s(value, bufferSize, ret->c_str());
		}
		return ret->size() + 1;
	}

#define PROP(in, out)                                                                                  \
	if (prop == in) {                                                                                  \
		if (value != NULL && bufferSize > 0) {                                                         \
			strcpy_s(value, bufferSize, out); /* FFS msvc - strncpy IS the secure version of strcpy */ \
		}                                                                                              \
		return (uint32_t)strlen(out) + 1;                                                              \
	}

	// Resonite determines controller type by using render model name, if it can't recognize - it will load generic controller
	switch (type) {
	case XCT_LEFT: {
		std::optional<const char*> leftHandPath = GetInteractionProfile()->GetLeftHandRenderModelName();
		if (leftHandPath.has_value()) {
			PROP(vr::Prop_RenderModelName_String, leftHandPath.value());
		} else {
			PROP(vr::Prop_RenderModelName_String, "renderLeftHand");
		}
		PROP(vr::Prop_RegisteredDeviceType_String, "oculus/F00BAAF00F_Controller_Left");
		break;
	}
	case XCT_RIGHT: {
		std::optional<const char*> rightHandPath = GetInteractionProfile()->GetRightHandRenderModelName();
		if (rightHandPath.has_value()) {
			PROP(vr::Prop_RenderModelName_String, rightHandPath.value());
		} else {
			PROP(vr::Prop_RenderModelName_String, "renderRightHand");
		}
		PROP(vr::Prop_RegisteredDeviceType_String, "oculus/F00BAAF00F_Controller_Right");
		break;
	}
	case XCT_TRACKED_OBJECT:
		PROP(vr::Prop_RenderModelName_String, "renderObject0");
		break;
	default:
		OOVR_ABORTF("Invalid controller type %d", type);
	}

	return XrTrackedDevice::GetStringTrackedDeviceProperty(prop, value, bufferSize, pErrorL);
}

ITrackedDevice::TrackedDeviceType XrController::GetHand()
{
	switch (type) {
	case XCT_LEFT:
		return HAND_LEFT;
	case XCT_RIGHT:
		return HAND_RIGHT;
	default:
		return HAND_NONE;
	}
}

void XrController::GetPose(vr::ETrackingUniverseOrigin origin, vr::TrackedDevicePose_t *pose, ETrackingStateType trackingState)
{
	XrTime time = 0;
	if (xr_gbl) {
		time = trackingState == TrackingStateType_Rendering ? xr_gbl->GetBestTime() : xr_gbl->GetCurrentTime();
		if (time <= 0) time = xr_gbl->GetBestTime(); // explicit frame-clock compatibility fallback
	}
	GetPoseAtTime(origin, pose, time);
}

void XrController::GetPose(vr::ETrackingUniverseOrigin origin, vr::TrackedDevicePose_t *pose,
    ETrackingStateType, double absTime)
{
	GetPoseAtTime(origin, pose, xr_time_math::absolute(absTime).value_or(0));
}

void XrController::GetPoseAtTime(vr::ETrackingUniverseOrigin origin, vr::TrackedDevicePose_t *pose, XrTime time)
{
	// Default to an invalid pose
	ZeroMemory(pose, sizeof(*pose));
	pose->bDeviceIsConnected = true;
	pose->bPoseIsValid = false;
	pose->eTrackingResult = vr::TrackingResult_Running_OutOfRange;

	BaseInput* input = GetUnsafeBaseInput();
	if (input == nullptr)
		return;

	// Lie and say the pose is valid if the actions haven't even been loaded yet.
	// This is a workaround for games like DCS, which appear to require valid poses before
	// it will even attempt to request the controller state (and thus create the actions).
	if (!input->AreActionsLoaded()) {
		pose->bPoseIsValid = true;
		pose->eTrackingResult = vr::TrackingResult_Running_OK;
	}

	if (!xr_gbl || time <= 0) return;
	XrSpace space = XR_NULL_HANDLE;

	// Specifically use grip pose, since that's what InteractionProfile::GetGripToSteamVRTransform uses
	GetBaseInput()->GetHandSpace(DeviceIndex(), space, false);

	if (!space)
		return;

	// Find the hand transform matrix, and include that
	glm::mat4 transform = profile.GetGripToSteamVRTransform(GetHand());

	const XrSpace base = xr_space_from_tracking_origin(origin);
	const XrSession session = xr_session.get();
	std::lock_guard<std::mutex> motionLock(motionMutex);
	const uint64_t originSerial = xr_gbl->poseHistoryResetSerial.load(std::memory_order_acquire);
	const XrTime originChange = xr_gbl->poseHistoryResetTime.load(std::memory_order_relaxed);
	XrTime sampleTime = input->GetSyncTime();
	if (sampleTime <= 0) sampleTime = xr_gbl->GetBestTime();
	const bool originChanged = originSerial != motionOriginSerial && (originChange <= 0 || sampleTime >= originChange);
	if (base != motionBase || space != motionSpace || session != motionSession || originChanged) {
		motionHistory.Clear(); motionSyncSerial = ~uint64_t(0); motionTime = 0;
		motionBase = base; motionSpace = space; motionSession = session;
		if (originChanged) motionOriginSerial = originSerial;
	}
	if (input->GetSyncSerial() != motionSyncSerial) {
		XrSpaceVelocity sampledVelocity{XR_TYPE_SPACE_VELOCITY};
		XrSpaceLocation sampledLocation{XR_TYPE_SPACE_LOCATION, &sampledVelocity};
		if (sampleTime > 0) {
			const XrResult result = xrLocateSpace(space, base, sampleTime, &sampledLocation);
			if (XR_FAILED(result)) sampledLocation.locationFlags = 0;
			// Store the actual runtime query time, never a new host timestamp on
			// an old/render-predicted physical sample. Observe once per action sync.
			motionHistory.Observe(sampleTime, sampledLocation, sampledVelocity);
		}
		motionSyncSerial = input->GetSyncSerial(); motionTime = sampleTime;
	}

	XrSpaceVelocity velocity{XR_TYPE_SPACE_VELOCITY};
	XrSpaceLocation location{XR_TYPE_SPACE_LOCATION, &velocity};
	bool located = false;
	if (time <= motionTime) located = motionHistory.Sample(time, location, velocity);
	if (!located) {
		const XrResult result = xrLocateSpace(space, base, time, &location);
		located = XR_SUCCEEDED(result);
		if (located) {
			auto finite = [](const XrVector3f &v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); };
			if (!finite(velocity.linearVelocity)) velocity.velocityFlags &= ~XR_SPACE_VELOCITY_LINEAR_VALID_BIT;
			if (!finite(velocity.angularVelocity)) velocity.velocityFlags &= ~XR_SPACE_VELOCITY_ANGULAR_VALID_BIT;
			XrSpaceLocation measuredLocation{XR_TYPE_SPACE_LOCATION};
			XrSpaceVelocity measuredVelocity{XR_TYPE_SPACE_VELOCITY};
			if (time >= motionTime && time-motionTime <= 100000000 &&
			    motionHistory.Sample(motionTime, measuredLocation, measuredVelocity)) {
				// Future rendering queries are never derivative-history samples.
				// Only missing fields can use the last genuinely measured velocity.
				if (!(velocity.velocityFlags & XR_SPACE_VELOCITY_LINEAR_VALID_BIT) &&
				    (measuredVelocity.velocityFlags & XR_SPACE_VELOCITY_LINEAR_VALID_BIT)) {
					velocity.linearVelocity = measuredVelocity.linearVelocity;
					velocity.velocityFlags |= XR_SPACE_VELOCITY_LINEAR_VALID_BIT;
				}
				if (!(velocity.velocityFlags & XR_SPACE_VELOCITY_ANGULAR_VALID_BIT) &&
				    (measuredVelocity.velocityFlags & XR_SPACE_VELOCITY_ANGULAR_VALID_BIT)) {
					velocity.angularVelocity = measuredVelocity.angularVelocity;
					velocity.velocityFlags |= XR_SPACE_VELOCITY_ANGULAR_VALID_BIT;
				}
			}
		}
	}
	if (located && xr_utils::PoseFromLocation(pose, location, velocity, transform)) {
		isPoseFromHandTracking = false;
		return;
	}
	GetPoseFromHandTracking(input, pose, origin, time);
	isPoseFromHandTracking = true;
}

void XrController::GetPoseFromHandTracking(BaseInput *input, vr::TrackedDevicePose_t *pose,
    vr::ETrackingUniverseOrigin origin, XrTime time)
{
	if (!xr_gbl->handTrackingProperties.supportsHandTracking || !input->handTrackers[(int)GetHand()]) return;
	XrHandJointsLocateInfoEXT locateInfo{XR_TYPE_HAND_JOINTS_LOCATE_INFO_EXT};
	locateInfo.baseSpace = xr_space_from_tracking_origin(origin);
	locateInfo.time = time;
	XrHandJointVelocitiesEXT velocities{XR_TYPE_HAND_JOINT_VELOCITIES_EXT};
	velocities.jointCount = XR_HAND_JOINT_COUNT_EXT;
	std::vector<XrHandJointVelocityEXT> jointVelocities(velocities.jointCount);
	velocities.jointVelocities = jointVelocities.data();
	XrHandJointLocationsEXT locations{XR_TYPE_HAND_JOINT_LOCATIONS_EXT};
	locations.jointCount = XR_HAND_JOINT_COUNT_EXT;
	std::vector<XrHandJointLocationEXT> jointLocations(locations.jointCount);
	locations.jointLocations = jointLocations.data(); locations.next = &velocities;
	const XrResult result = xr_ext->xrLocateHandJointsEXT(input->handTrackers[(int)GetHand()], &locateInfo, &locations);
	if (XR_SUCCEEDED(result)) xr_utils::PoseFromHandTracking(pose, locations, velocities, GetHand() == HAND_RIGHT);
}

vr::ETrackedDeviceClass XrController::GetTrackedDeviceClass()
{
	return vr::TrackedDeviceClass_Controller;
}

bool XrController::IsPoseFromHandTracking()
{
	return isPoseFromHandTracking;
}

bool XrController::IsHandTrackingValid()
{
	return isHandTrackingValid;
}

void XrController::SetHandTrackingValid(bool valid)
{
	isHandTrackingValid = valid;
}

const InteractionProfile* XrController::GetInteractionProfile()
{
	return &profile;
}
