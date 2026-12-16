#ifndef __ORTHOGRAPHICCAMERA_H__
#define __ORTHOGRAPHICCAMERA_H__

#include <glm/glm.hpp>

#include "Camera.h"

namespace Zyklon {

class OrthographicCamera : public Camera {
public:
	OrthographicCamera(float left, float right, float bottom, float top);

	// This happens when setting the transform, either by setting the position
	// or rotation not optimal if doing every single transform but were going to
	// do it anyway
	virtual void recalculateViewMatrix() override;
	// Perspective settings do not apply to an orthographic projection.
	void recalculatePerspectiveMatrix(float, float, float, float) override {}
};

}; // namespace Zyklon

#endif // __ORTHOGRAPHICCAMERA_H__
