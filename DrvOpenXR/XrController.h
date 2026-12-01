#pragma once

#include "Misc/Input/InteractionProfile.h"
#include "XrTrackedDevice.h"
#include "Misc/ControllerMotion.h"
#include <mutex>

class BaseInput;

class XrController : public XrTrackedDevice {
public:
	enum XrControllerType : int {
		XCT_LEFT,
		XCT_RIGHT,
		XCT_TRACKED_OBJECT,
	};

	explicit XrController(XrControllerType type, const InteractionProfile& profile);

	TrackedDeviceType GetHand() override;

	void GetPose(vr::ETrackingUniverseOrigin origin, vr::TrackedDevicePose_t* pose, ETrackingStateType trackingState) override;
	void GetPose(vr::ETrackingUniverseOrigin origin, vr::TrackedDevicePose_t *pose,
	    ETrackingStateType trackingState, double absTime) override;
	void GetPoseFromHandTracking(BaseInput* input, vr::TrackedDevicePose_t* pose,
	    vr::ETrackingUniverseOrigin origin, XrTime time);

	vr::ETrackedDeviceClass GetTrackedDeviceClass() override;

	const InteractionProfile* GetInteractionProfile() override;

	// properties
	bool GetBoolTrackedDeviceProperty(vr::ETrackedDeviceProperty prop, vr::ETrackedPropertyError* pErrorL) override;
	int32_t GetInt32TrackedDeviceProperty(vr::ETrackedDeviceProperty prop, vr::ETrackedPropertyError* pErrorL) override;
	uint64_t GetUint64TrackedDeviceProperty(vr::ETrackedDeviceProperty prop, vr::ETrackedPropertyError* pErrorL) override;
	uint32_t GetStringTrackedDeviceProperty(vr::ETrackedDeviceProperty prop, char* pchValue,
	    uint32_t unBufferSize, vr::ETrackedPropertyError* pErrorL) override;

	bool IsPoseFromHandTracking() override;
	bool IsHandTrackingValid() override;
	void SetHandTrackingValid(bool valid) override;

private:
	void GetPoseAtTime(vr::ETrackingUniverseOrigin origin, vr::TrackedDevicePose_t *pose, XrTime time);
	xr_utils::ControllerMotionHistory motionHistory;
	std::mutex motionMutex;
	uint64_t motionSyncSerial = ~uint64_t(0), motionOriginSerial = 0;
	XrTime motionTime = 0;
	XrSpace motionBase = XR_NULL_HANDLE, motionSpace = XR_NULL_HANDLE;
	XrSession motionSession = XR_NULL_HANDLE;
	XrControllerType type;
	const InteractionProfile& profile;
	bool isHandTrackingValid = false;
	bool isPoseFromHandTracking = false;
};
