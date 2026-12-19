#ifndef __SCENE_H__
#define __SCENE_H__

#include <zyklon_pch.h>

#include <Zyklon/Renderer/Camera/Camera.h>

#include "Core.h"
#include "UUID.h"

// TODO: be aware of the UUID consistency between scene and gameobject
namespace Zyklon {

class GameObject; // forward declaration of GameObject to avoid circular
				  // dependency

// TODO: make a scene tracking feature

class Scene : public std::enable_shared_from_this<Scene> {
	friend class GameObject;

public:
	Scene(const std::string &p_name = "New Scene");
	~Scene();

	void setName(const std::string &p_name) { m_name = p_name; }
	const std::string &getName() const { return m_name; }

	Ref<GameObject> createGameObject(const std::string &p_name = "Game Object");

	void destroyGameObject(Ref<GameObject> p_game_object);
	void destroyGameObject(const UUID &p_uuid);

	void removeGameObject(Ref<GameObject> p_game_object);
	void removeGameObject(const UUID &p_uuid);

	Ref<GameObject> getGameObject(const UUID &p_uuid);
	void addGameObject(const UUID &p_uuid, Ref<GameObject> p_game_object);
	const auto &getAllGameObjects() const { return m_all_game_objects; }
	void clearAllGameObjects();

	void update(const float p_dt);
	/* p_alpha in [0, 1): progress between the last two fixed updates. */
	void render(float p_alpha = 1.0f);

	// camera management
	void setActiveCamera(const Ref<Camera> p_camera)
	{
		m_active_camera = p_camera;
	}
	const Ref<Camera> getActiveCamera() const;

	void setUUID(const UUID &p_uuid) { m_uuid = p_uuid; }
	const UUID &getUUID() const { return m_uuid; }

private:
	UUID m_uuid;
	std::string m_name;
	Ref<Camera> m_active_camera;
	std::vector<Ref<GameObject>>
		m_root_game_objects; // game objects without parents
	std::unordered_map<UUID, Ref<GameObject>>
		m_all_game_objects; // all game objects in the scene with mapped UUID S
};

} // namespace Zyklon
#endif // __SCENE_H__