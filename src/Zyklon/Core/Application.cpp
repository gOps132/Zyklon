#include <zyklon_pch.h>

#include <Zyklon/Events/ApplicationEvent.h>
#include <Zyklon/Input/Input.h>

#include <Zyklon/Renderer/RenderCommand.h>
#include <Zyklon/Renderer/Renderer.h>
#include <Zyklon/Renderer/ShaderLibrary.h>

#include "Core.h"
#include "Window.h"
#include "Application.h"
#include "SceneManager.h"

namespace Zyklon {

Application *Application::s_instance = nullptr;

Application::Application()
{
	ZYKLON_CORE_ASSERT(!s_instance, "Application already exists!");
	ShaderLibrary::getInstance();

	s_instance = this;
	m_window = std::unique_ptr<Window>(Window::create());

	m_window->setEventCallback(BIND_EVENT_FN(Application::onEvent));
	m_window->setVsync(false);

	m_imgui_layer = new ImGuiLayer;
	pushOverlay(m_imgui_layer);
}

void Application::pushLayer(Layer *layer) { m_layer_stack.pushLayer(layer); }

void Application::pushOverlay(Layer *layer)
{
	m_layer_stack.pushOverlay(layer);
}

void Application::onEvent(Event &e)
{
	EventDispatcher dispatcher(e);
	dispatcher.Dispatch<WindowCloseEvent>(
		BIND_EVENT_FN(Application::onWindowClose));

	for (auto it = m_layer_stack.end(); it != m_layer_stack.begin();) {
		(*--it)->onEvent(e);
		if (e.handled)
			break;
	}
}

void Application::run()
{
	while (m_running) {
		double time = m_window->getTime();
		Timestep frame_time(static_cast<float>(time - m_last_frame_time));
		m_last_frame_time = time;

		// Simulation runs at a fixed rate independent of the frame rate.
		m_fixed_timestep.advance(frame_time);
		const Timestep fixed_dt(static_cast<float>(m_fixed_timestep.getStep()));
		while (m_fixed_timestep.step()) {
			SceneManager::getInstance().update(fixed_dt);
			for (Layer *layer : m_layer_stack)
				layer->onFixedUpdate(fixed_dt);
		}

		for (Layer *layer : m_layer_stack)
			layer->onUpdate(frame_time);

		Zyklon::RenderCommand::setClearColor({0.1f, 0.1f, 0.1f, 1.0f});
		Zyklon::RenderCommand::clear();

		SceneManager::getInstance().render(m_fixed_timestep.alpha());

		// TODO: Putting these on a seperate render thread
		m_imgui_layer->begin();
		for (Layer *layer : m_layer_stack)
			layer->onImguiRender();
		m_imgui_layer->end();

		m_window->onUpdate();
	}
}

bool Application::onWindowClose(WindowCloseEvent &e)
{
	m_running = false;
	return true;
}

} // namespace Zyklon