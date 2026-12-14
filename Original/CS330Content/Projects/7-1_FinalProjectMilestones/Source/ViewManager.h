///////////////////////////////////////////////////////////////////////////////
// viewmanager.h
// ============
// manage the viewing of 3D objects within the viewport
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//  Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "ShaderManager.h"
#include "camera.h"

// GLFW library
#include "GLFW/glfw3.h"

class ViewManager
{
public:
    // Constructor stores shader manager pointer and creates the global camera.
    // The camera is global (static namespace) so callbacks can access it.
    ViewManager(ShaderManager* pShaderManager);

    // Destructor frees camera memory and clears pointers.
    ~ViewManager();

    // GLFW cursor position callback.
    static void Mouse_Position_Callback(GLFWwindow* window, double xMousePos, double yMousePos);

    // GLFW scroll callback.
    // Scroll wheel is used to adjust movement speed scalar, not FOV.
    static void Mouse_Scroll_Callback(GLFWwindow* window, double xOffset, double yOffset);

private:
    // Shader manager used to send view and projection matrices to GPU.
    ShaderManager* m_pShaderManager;

    // Handle to the active GLFW window, required for polling input state.
    GLFWwindow* m_pWindow;

    // Polls keyboard state each frame and applies movement/toggles.
    // Kept private because it is an internal per-frame step.
    void ProcessKeyboardEvents();

public:
    // Creates the GLFW window and registers callbacks.
    GLFWwindow* CreateDisplayWindow(const char* windowTitle);

    // Builds per-frame view and projection matrices and updates the shader.
    void PrepareSceneView();
};
