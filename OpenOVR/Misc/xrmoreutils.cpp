//
// Created by ZNix on 15/03/2021.
//

#include "stdafx.h"

#include "xrmoreutils.h"
#include <convert.h>
#include <cmath>

bool xr_utils::PoseFromSpace(vr::TrackedDevicePose_t* pose, XrSpace space, vr::ETrackingUniverseOrigin origin,
    std::optional<glm::mat4> extraTransform, std::optional<XrTime> requestedTime, XrSpaceVelocity *rawVelocity)
{
	auto baseSpace = xr_space_from_tracking_origin(origin);

	XrSpaceVelocity velocity{ XR_TYPE_SPACE_VELOCITY };
	XrSpaceLocation info{ XR_TYPE_SPACE_LOCATION, &velocity, 0, {} };

	const XrTime time = requestedTime.value_or(xr_gbl->GetBestTime());
	if (time <= 0) return false;
	const XrResult result = xrLocateSpace(space, baseSpace, time, &info);
	if (XR_FAILED(result)) return false;
	if (rawVelocity) *rawVelocity = velocity;
	return PoseFromLocation(pose, info, velocity, extraTransform);
}

bool xr_utils::PoseFromLocation(vr::TrackedDevicePose_t *pose, const XrSpaceLocation &info,
    const XrSpaceVelocity &velocity, std::optional<glm::mat4> extraTransform)
{
	const auto required = XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
	if ((info.locationFlags & required) != required)
		return false;

	XrPosef checkedPose = info.pose;
	for (float value : {checkedPose.position.x, checkedPose.position.y, checkedPose.position.z})
		if (!std::isfinite(value)) return false;
	auto &q = checkedPose.orientation;
	const double norm = std::sqrt(double(q.x)*q.x + double(q.y)*q.y + double(q.z)*q.z + double(q.w)*q.w);
	if (!std::isfinite(norm) || norm < 1e-10) return false;
	q.x = float(q.x/norm); q.y = float(q.y/norm); q.z = float(q.z/norm); q.w = float(q.w/norm);
	glm::mat4 mat = X2G_om34_pose(checkedPose);

	// Apply the extra transform if required - this is applied first, since it's used to swap between the
	// grip and steamvr hand spaces.
	if (extraTransform) {
		mat = mat * extraTransform.value();
	}

	pose->bDeviceIsConnected = true;
	pose->bPoseIsValid = (info.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT) != 0;
	pose->mDeviceToAbsoluteTracking = G2S_m34(mat);
	pose->eTrackingResult = pose->bPoseIsValid ? vr::TrackingResult_Running_OK : vr::TrackingResult_Running_OutOfRange;
	// Runtime values are valid independently; absent/non-finite fields stay zero.
	auto finite = [](const XrVector3f &v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); };
	if ((velocity.velocityFlags & XR_SPACE_VELOCITY_LINEAR_VALID_BIT) && finite(velocity.linearVelocity))
		pose->vVelocity = X2S_v3f(velocity.linearVelocity);
	else pose->vVelocity = {};
	if ((velocity.velocityFlags & XR_SPACE_VELOCITY_ANGULAR_VALID_BIT) && finite(velocity.angularVelocity))
		pose->vAngularVelocity = X2S_v3f(velocity.angularVelocity);
	else pose->vAngularVelocity = {};
	if (extraTransform) {
		const glm::vec3 lever = glm::mat3(X2G_om34_pose(checkedPose)) * glm::vec3(extraTransform.value()[3]);
		const auto &w = pose->vAngularVelocity.v;
		const glm::vec3 extra = glm::cross(glm::vec3(w[0], w[1], w[2]), lever);
		for (int i=0; i<3; ++i) pose->vVelocity.v[i] += extra[i];
	}
	return true;
}

void xr_utils::PoseFromHandTracking(vr::TrackedDevicePose_t* pose, XrHandJointLocationsEXT locations, XrHandJointVelocitiesEXT velocities, bool isRight)
{
	const int boneToUse = XR_HAND_JOINT_PALM_EXT;
	if (!locations.isActive || locations.jointCount <= boneToUse || velocities.jointCount <= boneToUse ||
	    !locations.jointLocations || !velocities.jointVelocities) return;
	const auto &palm = locations.jointLocations[boneToUse];
	const auto &jointVelocity = velocities.jointVelocities[boneToUse];
	XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};
	location.locationFlags = palm.locationFlags; location.pose = palm.pose;
	XrSpaceVelocity velocity{XR_TYPE_SPACE_VELOCITY};
	velocity.velocityFlags = jointVelocity.velocityFlags;
	velocity.linearVelocity = jointVelocity.linearVelocity;
	velocity.angularVelocity = jointVelocity.angularVelocity;
	const glm::mat4 transform = GetMat4x4FromOriginAndEulerRotations(
	    { isRight ? -0.09 : 0.09, -0.03, -0.09 },
	    { 0.0, isRight ? 45.0 : -45.0, isRight ? 90.0 : -90.0 });
	PoseFromLocation(pose, location, velocity, transform);
}
