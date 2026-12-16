#include <doctest/doctest.h>

#include <Zyklon/Core/LayerStack.h>
#include <Zyklon/Events/ApplicationEvent.h>
#include <Zyklon/Events/Event.h>
#include <Zyklon/Events/KeyEvent.h>

#include <memory>
#include <string>
#include <vector>

using Zyklon::EventCategoryApplication;
using Zyklon::EventCategoryInput;
using Zyklon::EventCategoryKeyboard;
using Zyklon::EventCategoryMouse;
using Zyklon::EventDispatcher;
using Zyklon::KeyPressedEvent;
using Zyklon::Layer;
using Zyklon::LayerStack;
using Zyklon::WindowResizeEvent;

namespace {

struct ProbeLayer : public Layer {
	int attach_count = 0;
	int *detach_counter = nullptr;

	ProbeLayer(const std::string &name, int *detached_out = nullptr)
		: Layer(name), detach_counter(detached_out)
	{
	}

	void onAttach() override { ++attach_count; }
	void onDetach() override
	{
		if (detach_counter) {
			++(*detach_counter);
		}
	}
};

std::vector<std::string> collectNames(LayerStack &stack)
{
	std::vector<std::string> names;
	for (Layer *layer : stack) {
		names.push_back(layer->getName());
	}
	return names;
}

} // namespace

TEST_CASE("LayerStack insertion order, pop edge cases, and destructor cleanup")
{
	int l1_detaches = 0;
	int l2_detaches = 0;
	int l3_detaches = 0;
	int o1_detaches = 0;
	int o2_detaches = 0;

	// Popped layers stay caller-owned; unpopped layers are deleted by ~LayerStack.
	std::unique_ptr<ProbeLayer> popped_l1;
	std::unique_ptr<ProbeLayer> popped_o1;

	{
		LayerStack stack;

		auto *l1 = new ProbeLayer("L1", &l1_detaches);
		auto *o1 = new ProbeLayer("O1", &o1_detaches);
		auto *l2 = new ProbeLayer("L2", &l2_detaches);
		auto *o2 = new ProbeLayer("O2", &o2_detaches);

		stack.pushLayer(l1);
		stack.pushOverlay(o1);
		stack.pushLayer(l2);
		stack.pushOverlay(o2);

		CHECK(l1->attach_count == 1);
		CHECK(o1->attach_count == 1);
		CHECK(l2->attach_count == 1);
		CHECK(o2->attach_count == 1);

		// Layers always precede overlays regardless of interleaved push order.
		CHECK(collectNames(stack) ==
			  std::vector<std::string>{"L1", "L2", "O1", "O2"});

		// Cross-popping or popping an unpushed layer must be a no-op.
		ProbeLayer unpushed("Unpushed");
		stack.pop_layer(o1);
		stack.pop_overlay(l1);
		stack.pop_overlay(&unpushed);
		stack.pop_layer(&unpushed);
		CHECK(o1_detaches == 0);
		CHECK(l1_detaches == 0);
		CHECK(collectNames(stack) ==
			  std::vector<std::string>{"L1", "L2", "O1", "O2"});

		// Popping L1 must keep m_layer_insert_index before overlays for L3.
		stack.pop_layer(l1);
		popped_l1.reset(l1);
		CHECK(l1_detaches == 1);

		auto *l3 = new ProbeLayer("L3", &l3_detaches);
		stack.pushLayer(l3);
		CHECK(collectNames(stack) ==
			  std::vector<std::string>{"L2", "L3", "O1", "O2"});

		// Popping an overlay twice only detaches once.
		stack.pop_overlay(o1);
		popped_o1.reset(o1);
		stack.pop_overlay(o1);
		CHECK(o1_detaches == 1);
		CHECK(collectNames(stack) ==
			  std::vector<std::string>{"L2", "L3", "O2"});
	}

	// Remaining layers/overlays were detached and freed when stack went out of scope.
	CHECK(l2_detaches == 1);
	CHECK(l3_detaches == 1);
	CHECK(o2_detaches == 1);
}

TEST_CASE("EventDispatcher type matching, handled short-circuit, and categories")
{
	KeyPressedEvent key_event(65, 2);

	CHECK(key_event.isInCategory(EventCategoryKeyboard));
	CHECK(key_event.isInCategory(EventCategoryInput));
	CHECK_FALSE(key_event.isInCategory(EventCategoryMouse));
	CHECK_FALSE(key_event.isInCategory(EventCategoryApplication));
	CHECK_FALSE(key_event.handled);

	EventDispatcher dispatcher(key_event);

	bool resize_called = false;
	const bool dispatched_resize = dispatcher.Dispatch<WindowResizeEvent>(
		[&](WindowResizeEvent &) {
			resize_called = true;
			return true;
		});
	CHECK_FALSE(dispatched_resize);
	CHECK_FALSE(resize_called);
	CHECK_FALSE(key_event.handled);

	// Matching handler returning false reports match without marking handled.
	int key_calls = 0;
	const bool dispatched_unhandled = dispatcher.Dispatch<KeyPressedEvent>(
		[&](KeyPressedEvent &e) {
			++key_calls;
			CHECK(e.GetKeyCode() == 65);
			CHECK(e.GetRepeatCount() == 2);
			return false;
		});
	CHECK(dispatched_unhandled);
	CHECK(key_calls == 1);
	CHECK_FALSE(key_event.handled);

	// Matching handler returning true marks event handled for downstream short-circuit.
	const bool dispatched_handled = dispatcher.Dispatch<KeyPressedEvent>(
		[&](KeyPressedEvent &) {
			++key_calls;
			return true;
		});
	CHECK(dispatched_handled);
	CHECK(key_calls == 2);
	CHECK(key_event.handled);

	bool downstream_called = false;
	if (!key_event.handled) {
		dispatcher.Dispatch<KeyPressedEvent>([&](KeyPressedEvent &) {
			downstream_called = true;
			return true;
		});
	}
	CHECK_FALSE(downstream_called);

	WindowResizeEvent resize_event(1280, 720);
	CHECK(resize_event.isInCategory(EventCategoryApplication));
	CHECK_FALSE(resize_event.isInCategory(EventCategoryInput));
}
