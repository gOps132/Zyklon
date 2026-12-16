#include <doctest/doctest.h>

#include <Zyklon/Components/Component.h>
#include <Zyklon/Core/GameObject.h>

#include <glm/glm.hpp>

using Zyklon::Component;
using Zyklon::createRef;
using Zyklon::GameObject;
using Zyklon::Ref;

namespace {

struct TrackingComponent : public Component {
	int attach_count = 0;
	int detach_count = 0;

	TrackingComponent(const std::string &name = "Tracking") : Component(name) {}

	void onAttach() override { ++attach_count; }
	void onDetach() override { ++detach_count; }
};

void checkVec3Near(const glm::vec3 &actual, const glm::vec3 &expected,
				   float eps = 1e-4f)
{
	CHECK(actual.x == doctest::Approx(expected.x).epsilon(eps));
	CHECK(actual.y == doctest::Approx(expected.y).epsilon(eps));
	CHECK(actual.z == doctest::Approx(expected.z).epsilon(eps));
}

} // namespace

TEST_CASE("GameObject local TRS composition and hierarchy dirty propagation")
{
	SUBCASE("local matrix composes scale, then rotation, then translation")
	{
		auto obj = createRef<GameObject>("TRS");
		obj->setLocalPosition({1.0f, 2.0f, 3.0f});
		obj->setLocalRotation({0.0f, 0.0f, 90.0f});
		obj->setLocalScale({2.0f, 3.0f, 4.0f});

		const glm::mat4 local = obj->getLocalTransformationMatrix();
		const glm::vec4 transformed = local * glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
		// (1,0,0) * scale(2,3,4) = (2,0,0) -> rotZ(90) = (0,2,0) -> + (1,2,3)
		checkVec3Near(glm::vec3(transformed), {1.0f, 4.0f, 3.0f});
	}

	SUBCASE("ancestor mutations invalidate cached world transforms across depth")
	{
		auto grandparent = createRef<GameObject>("Grandparent");
		auto parent = createRef<GameObject>("Parent");
		auto child = createRef<GameObject>("Child");

		parent->setParent(grandparent);
		child->setParent(parent);

		grandparent->setLocalPosition({10.0f, 0.0f, 0.0f});
		parent->setLocalPosition({0.0f, 5.0f, 0.0f});
		child->setLocalPosition({0.0f, 0.0f, 2.0f});

		// Prime world transform caches down the hierarchy.
		glm::vec3 world_pos(child->getWorldTransformationMatrix()[3]);
		checkVec3Near(world_pos, {10.0f, 5.0f, 2.0f});

		// Mutate grandparent only; both parent and child caches must invalidate.
		grandparent->setLocalPosition({-4.0f, 1.0f, 0.0f});
		grandparent->setLocalScale({2.0f, 2.0f, 2.0f});

		world_pos = glm::vec3(child->getWorldTransformationMatrix()[3]);
		checkVec3Near(world_pos, {-4.0f, 11.0f, 4.0f});

		// Reparenting detaches from old ancestor and recomputes in new parent.
		auto alt_parent = createRef<GameObject>("AltParent");
		alt_parent->setLocalPosition({100.0f, 0.0f, 0.0f});
		child->setParent(alt_parent);

		grandparent->setLocalPosition({999.0f, 999.0f, 999.0f});
		world_pos = glm::vec3(child->getWorldTransformationMatrix()[3]);
		checkVec3Near(world_pos, {100.0f, 0.0f, 2.0f});

		// Detaching to root restores world == local.
		child->setParent(nullptr);
		world_pos = glm::vec3(child->getWorldTransformationMatrix()[3]);
		checkVec3Near(world_pos, {0.0f, 0.0f, 2.0f});
	}
}

TEST_CASE("GameObject isActiveInHierarchy reflects full ancestor chain")
{
	auto grandparent = createRef<GameObject>("GP");
	auto parent = createRef<GameObject>("P");
	auto child = createRef<GameObject>("C");

	parent->setParent(grandparent);
	child->setParent(parent);

	CHECK(child->isActive());
	CHECK(child->isActiveInHierarchy());

	grandparent->setActive(false);
	CHECK(child->isActive());
	CHECK_FALSE(parent->isActiveInHierarchy());
	CHECK_FALSE(child->isActiveInHierarchy());

	grandparent->setActive(true);
	parent->setActive(false);
	CHECK_FALSE(child->isActiveInHierarchy());

	parent->setActive(true);
	child->setActive(false);
	CHECK_FALSE(child->isActiveInHierarchy());
	CHECK(parent->isActiveInHierarchy());
}

TEST_CASE("GameObject component attach, deduplication, and removal rules")
{
	auto owner = createRef<GameObject>("Owner");
	auto other = createRef<GameObject>("Other");

	CHECK(owner->getComponent<TrackingComponent>() == nullptr);

	auto first = owner->addComponent<TrackingComponent>("Primary");
	REQUIRE(first != nullptr);
	CHECK(first->attach_count == 1);
	CHECK(first->detach_count == 0);
	CHECK(first->getOwner() == owner);
	CHECK(owner->getComponent<TrackingComponent>() == first);

	// Duplicate type returns existing component without re-attaching.
	auto duplicate = owner->addComponent<TrackingComponent>("Duplicate");
	CHECK(duplicate == first);
	CHECK(first->attach_count == 1);

	// Null and foreign removals must not remove owner's component.
	auto foreign = other->addComponent<TrackingComponent>("Foreign");
	owner->removeComponent(nullptr);
	owner->removeComponent(foreign);
	CHECK(owner->getComponent<TrackingComponent>() == first);
	CHECK(first->detach_count == 0);
	CHECK(foreign->detach_count == 0);

	// Valid removal detaches once and allows a fresh instance to be attached.
	owner->removeComponent(first);
	CHECK(first->detach_count == 1);
	CHECK(owner->getComponent<TrackingComponent>() == nullptr);

	auto replacement = owner->addComponent<TrackingComponent>("Replacement");
	CHECK(replacement != first);
	CHECK(replacement->attach_count == 1);
	CHECK(owner->getComponent<TrackingComponent>() == replacement);
}
