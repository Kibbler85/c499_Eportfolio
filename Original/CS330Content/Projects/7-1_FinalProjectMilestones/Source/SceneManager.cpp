///////////////////////////////////////////////////////////////////////////////
// shadermanager.cpp
// ============
// manage the loading and rendering of 3D scenes
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager *pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glGenTextures(1, &m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.ambientColor = m_objectMaterials[index].ambientColor;
			material.ambientStrength = m_objectMaterials[index].ambientStrength;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(true);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationX * rotationY * rotationZ * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.ambientColor", material.ambientColor);
			m_pShaderManager->setFloatValue("material.ambientStrength", material.ambientStrength);
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/


/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
    // reset texture count
    m_loadedTextures = 0;

    // Only one instance of a particular mesh needs to be loaded
    // no matter how many times it is drawn in the rendered 3D scene.

    // Floor
    m_basicMeshes->LoadPlaneMesh();

    // Dog body, tail, legs, muzzle
    m_basicMeshes->LoadBoxMesh();

    // Head
    m_basicMeshes->LoadSphereMesh();

    // Ears
    m_basicMeshes->LoadConeMesh();

    // Bowls
    m_basicMeshes->LoadCylinderMesh();

    // --------- Load textures for the scene ---------
    CreateGLTexture("Textures/dog_leg.png", "DOG_LEG");
    CreateGLTexture("Textures/dog_tail.png", "DOG_TAIL");
    CreateGLTexture("Textures/dog_ear.png", "DOG_EAR");
    CreateGLTexture("Textures/dog_muzzle.png", "DOG_MUZZLE");
    CreateGLTexture("Textures/dog_body.png", "DOG_BODY");
    CreateGLTexture("Textures/dog_head.png", "DOG_HEAD");
    CreateGLTexture("Textures/beige_carpet.png", "BEIGE_CARPET");
    CreateGLTexture("Textures/green_rug.png", "GREEN_RUG");
    CreateGLTexture("Textures/white_wall.png", "WHITE_WALL");
    CreateGLTexture("Textures/rusticwood.png", "WOOD");
    CreateGLTexture("Textures/foilage_leaves.png", "LEAVES");
    CreateGLTexture("Textures/ceramic_dishes.png", "DISHES");
    CreateGLTexture("Textures/flower_pot.png", "POT");

    // Bind all loaded textures to OpenGL texture units
    BindGLTextures();

    // --------- NEW: define materials & lights once ---------
    DefineObjectMaterials();
    SetupSceneLights();
}

    /***********************************************************
     *  DefineObjectMaterials()
     *
     *  This method is used to define the material properties
     *  for all objects in the 3D scene. Each material controls
     *  how the object reacts to the Phong lighting model.
     ***********************************************************/
    void SceneManager::DefineObjectMaterials()
    {
        m_objectMaterials.clear();

        // ----------------- FLOOR (Beige Carpet) -----------------
        OBJECT_MATERIAL floorMat;
        floorMat.tag = "MAT_FLOOR";
        floorMat.ambientColor = glm::vec3(1.0f, 1.0f, 1.0f);
        floorMat.ambientStrength = 0.06f;                  
        floorMat.diffuseColor = glm::vec3(0.05f, 0.05f, 0.05f); 
        floorMat.specularColor = glm::vec3(0.02f, 0.02f, 0.02f); 
        floorMat.shininess = 2.0f;                   
        m_objectMaterials.push_back(floorMat);

        // ----------------- WALL (White Wall Texture) -----------------
        OBJECT_MATERIAL wallMat;
        wallMat.tag = "MAT_WALL";
        wallMat.ambientColor = glm::vec3(1.0f, 1.0f, 1.0f);
        wallMat.ambientStrength = 0.03f;
        wallMat.diffuseColor = glm::vec3(0.55f, 0.55f, 0.55f);
        wallMat.specularColor = glm::vec3(0.02f, 0.02f, 0.02f);
        wallMat.shininess = 2.0f;
        m_objectMaterials.push_back(wallMat);

        // ----------------- GREEN RUG -----------------
        OBJECT_MATERIAL rugMat;
        rugMat.tag = "MAT_RUG";
        rugMat.ambientColor = glm::vec3(1.0f, 1.0f, 1.0f);
        rugMat.ambientStrength = 0.15;                   
        rugMat.diffuseColor = glm::vec3(0.05f, 0.05f, 0.05f); // darker
        rugMat.specularColor = glm::vec3(0.03f, 0.03f, 0.03f);
        rugMat.shininess = 0.0f;
        m_objectMaterials.push_back(rugMat);

        // ----------------- LUNA (Dog Body / Fur) -----------------
        OBJECT_MATERIAL lunaMat;
        lunaMat.tag = "MAT_LUNA";
        lunaMat.ambientColor = glm::vec3(1.0f, 1.0f, 1.0f);
        lunaMat.ambientStrength = 0.20f;     
        lunaMat.diffuseColor = glm::vec3(1.0f, 1.0f, 1.0f);
        lunaMat.specularColor = glm::vec3(0.08f, 0.08f, 0.08f);  
        lunaMat.shininess = 8.0f;      // softer, broader highlights
        m_objectMaterials.push_back(lunaMat);

        // -------- CABINET WOOD (chiro cabinet) --------
        OBJECT_MATERIAL cabinetWood;
        cabinetWood.tag = "MAT_CABINET_WOOD";
        cabinetWood.ambientColor = glm::vec3(1.0f, 1.0f, 1.0f);
        cabinetWood.ambientStrength = 0.05f;
        cabinetWood.diffuseColor = glm::vec3(0.70f, 0.58f, 0.45f);  // warm brown
        cabinetWood.specularColor = glm::vec3(0.02f, 0.02f, 0.02f);
        cabinetWood.shininess = 1.0f;
        m_objectMaterials.push_back(cabinetWood);

        // -------- CABINET GLASS --------
        OBJECT_MATERIAL cabinetGlass;
        cabinetGlass.tag = "MAT_CABINET_GLASS";
        cabinetGlass.ambientColor = glm::vec3(1.0f, 1.0f, 1.0f);
        cabinetGlass.ambientStrength = 0.02f;
        cabinetGlass.diffuseColor = glm::vec3(0.20f, 0.20f, 0.20f);
        cabinetGlass.specularColor = glm::vec3(0.03f, 0.03f, 0.03f);
        cabinetGlass.shininess = 8.0f;
        m_objectMaterials.push_back(cabinetGlass);

        // -------- CERAMIC (plates, bowls) --------
        OBJECT_MATERIAL ceramicMat;
        ceramicMat.tag = "MAT_CERAMIC";
        ceramicMat.ambientColor = glm::vec3(1.0f, 1.0f, 1.0f);
        ceramicMat.ambientStrength = 0.20f;
        ceramicMat.diffuseColor = glm::vec3(10.0f, 10.0f, 10.0f);
        ceramicMat.specularColor = glm::vec3(0.45f, 0.45f, 0.45f);
        ceramicMat.shininess = 1.0f;
        m_objectMaterials.push_back(ceramicMat);

        // ----------------- Plant -----------------
        OBJECT_MATERIAL plantMat;
        plantMat.tag = "MAT_PLANT";
        plantMat.ambientColor = glm::vec3(1.0f, 1.0f, 1.0f);
        plantMat.ambientStrength = 0.05f;
        plantMat.diffuseColor = glm::vec3(1.0f, 1.0f, 1.0f);
        plantMat.specularColor = glm::vec3(0.05f, 0.05f, 0.05f);
        plantMat.shininess = 1.0f;
        m_objectMaterials.push_back(plantMat);

        // ----------------- LUNA LEGS (softer, less shiny) -----------------
        OBJECT_MATERIAL lunaLegMat;
        lunaLegMat.tag = "MAT_LUNA_LEGS";
        lunaLegMat.ambientColor = glm::vec3(1.0f, 1.0f, 1.0f);
        lunaLegMat.ambientStrength = 0.20f;
        lunaLegMat.diffuseColor = glm::vec3(5.0f, 5.0f, 5.0f);  
        lunaLegMat.specularColor = glm::vec3(0.0f, 0.0f, 0.0f); 
        lunaLegMat.shininess = 0.03f;                              
        m_objectMaterials.push_back(lunaLegMat);

}

    /***********************************************************
     *  SetupSceneLights()
     *
     *  Configure the four light sources that illuminate the 3D
     *  scene. Values are tuned for soft, even room lighting
     *  with visible shadows and no hard “spotlight cone”.
     ***********************************************************/
    void SceneManager::SetupSceneLights()
    {
        if (m_pShaderManager == NULL)
        {
            return;
        }

        // LIGHT 0: strong key from left side
        m_pShaderManager->setVec3Value(
            "lightSources[0].position",
            glm::vec3(-8.0f, 3.0f, 4.0f));  // left of Luna, a bit above

        // tiny ambient so room does not glow
        m_pShaderManager->setVec3Value(
            "lightSources[0].ambientColor",
            glm::vec3(0.01f, 0.01f, 0.01f));

        // fairly bright diffuse
        m_pShaderManager->setVec3Value(
            "lightSources[0].diffuseColor",
            glm::vec3(0.7f, 0.7f, 0.7f));

        // specular for some highlights
        m_pShaderManager->setVec3Value(
            "lightSources[0].specularColor",
            glm::vec3(0.25f, 0.25f, 0.25f));

        m_pShaderManager->setFloatValue("lightSources[0].focalStrength", 8.0f);
        m_pShaderManager->setFloatValue("lightSources[0].specularIntensity", 0.15f);

		// LIGHT 1: Set Left Side Light to allow for shadow effects
        m_pShaderManager->setVec3Value("lightSources[1].position", glm::vec3(-50.0f, 0.0f, 0.0f));
        m_pShaderManager->setVec3Value("lightSources[1].ambientColor", glm::vec3(0.0f, 0.0f, 0.0f));
        m_pShaderManager->setVec3Value("lightSources[1].diffuseColor", glm::vec3(0.0f, 0.0f, 0.0f));
        m_pShaderManager->setVec3Value("lightSources[1].specularColor", glm::vec3(0.0f, 0.0f, 0.0f));
        m_pShaderManager->setFloatValue("lightSources[1].focalStrength", 0.05f);
        m_pShaderManager->setFloatValue("lightSources[1].specularIntensity", 1.0f);

		// LIGHT 2: Set Rigth Side Light to allow for shadow effects
        m_pShaderManager->setVec3Value("lightSources[2].position", glm::vec3(50.0f, 0.0f, 0.0f));
        m_pShaderManager->setVec3Value("lightSources[2].ambientColor", glm::vec3(0.0f, 0.0f, 0.0f));
        m_pShaderManager->setVec3Value("lightSources[2].diffuseColor", glm::vec3(0.0f, 0.0f, 0.0f));
        m_pShaderManager->setVec3Value("lightSources[2].specularColor", glm::vec3(0.0f, 0.0f, 0.0f));
        m_pShaderManager->setFloatValue("lightSources[2].focalStrength", 0.05f);
        m_pShaderManager->setFloatValue("lightSources[2].specularIntensity", 1.0f);

		// LIGHT 3: Set Center Light to allow for shadow effects
        m_pShaderManager->setVec3Value("lightSources[3].position", glm::vec3(0.0f, 0.0f, 0.0f));
        m_pShaderManager->setVec3Value("lightSources[3].ambientColor", glm::vec3(0.0f, 0.0f, 0.0f));
        m_pShaderManager->setVec3Value("lightSources[3].diffuseColor", glm::vec3(0.0f, 0.0f, 0.0f));
        m_pShaderManager->setVec3Value("lightSources[3].specularColor", glm::vec3(0.0f, 0.0f, 0.0f));
        m_pShaderManager->setFloatValue("lightSources[3].focalStrength", 0.05f);
        m_pShaderManager->setFloatValue("lightSources[3].specularIntensity", 1.0f);

        m_pShaderManager->setIntValue("bUseLighting", true);
    }


/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
    glm::vec3 scaleXYZ;
    float XrotationDegrees = 0.0f;
    float YrotationDegrees = 0.0f;
    float ZrotationDegrees = 0.0f;
    glm::vec3 positionXYZ;

    /* FLOOR (box with thickness, textured beige carpet) */
    SetShaderMaterial("MAT_FLOOR");

    // width (X), thickness (Y), depth (Z)
    scaleXYZ = glm::vec3(60.0f, 0.2f, 60.0f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;

    // center the floor and put its top at y = 0
    positionXYZ = glm::vec3(0.0f, -0.1f, 0.0f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    // do not tint the texture
    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("BEIGE_CARPET");
    SetTextureUVScale(8.0f, 8.0f); // lots of tiling so it doesn’t stretch

    m_basicMeshes->DrawBoxMesh();


    /* BACK WALL (box with thickness, textured white wall) */
    SetShaderMaterial("MAT_WALL");

    // width (X), height (Y), thickness (Z)
    scaleXYZ = glm::vec3(60.0f, 25.0f, 0.5f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 180.0f;
    ZrotationDegrees = 0.0f;

    // sit the wall on the floor, behind Luna
    positionXYZ = glm::vec3(0.0f, 12.5f, -15.0f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    // keep color neutral so the texture shows correctly
    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("WHITE_WALL");
    SetTextureUVScale(2.0f, 2.0f); // modest tiling so the wall texture reads

    m_basicMeshes->DrawBoxMesh();


    /* RUG (box with thickness, sitting ON the floor) */
    SetShaderMaterial("MAT_RUG");

    scaleXYZ = glm::vec3(13.0f, 0.10f, 7.0f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;

    // floor top is at y = 0, so center rug slightly above
    positionXYZ = glm::vec3(0.0f, 0.15f, 4.0f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("GREEN_RUG");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();


    /* COLORS FOR LUNA (kept for reference if you want solid colors anywhere) */
    glm::vec4 coatColor(0.1f, 0.1f, 0.1f, 1.0f);  // dark coat
    glm::vec4 tanColor(0.8f, 0.7f, 0.5f, 1.0f);   // tan markings

    // Use the same lighting material for all of Luna’s shapes
    SetShaderMaterial("MAT_LUNA");

    /* BODY (stretched sphere, textured) */
    scaleXYZ = glm::vec3(4.5f, 1.25f, 0.9f);   // X = length, Y = height, Z = width
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(0.0f, 0.7f, 4.0f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DOG_BODY");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawSphereMesh();

    /* HEAD (sphere, attached to body front) */
    scaleXYZ = glm::vec3(1.0f, 1.0f, 1.0f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 95.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(-4.0f, 1.65f, 4.6f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DOG_HEAD");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawSphereMesh();

    /* MUZZLE (box in front of head) */
    scaleXYZ = glm::vec3(1.5f, 0.5f, 0.35f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 75.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(-4.33f, 1.65f, 5.7f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DOG_MUZZLE");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

    /* LEFT EAR (cone and touching head) */
    scaleXYZ = glm::vec3(0.45f, 0.95f, 0.45f);  // Y is ear height
    XrotationDegrees = 10.0f;
    YrotationDegrees = -10.0f;
    ZrotationDegrees = 25.0f;
    positionXYZ = glm::vec3(-4.5f, 2.2f, 4.5f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DOG_EAR");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawConeMesh();

    /* RIGHT EAR (cone, mirrored and touching head) */
    scaleXYZ = glm::vec3(0.45f, 0.95f, 0.45f);  // Y is ear height
    XrotationDegrees = 0.0f;
    YrotationDegrees = -5.0f;
    ZrotationDegrees = -20.0f;
    positionXYZ = glm::vec3(-3.6f, 2.3f, 4.7f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DOG_EAR");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawConeMesh();

    /* FRONT LEFT LEG (box) */
    SetShaderMaterial("MAT_LUNA_LEGS");

    scaleXYZ = glm::vec3(0.35f, 2.3f, 0.35f);
    XrotationDegrees = -15.0f;
    YrotationDegrees = 30.0f;
    ZrotationDegrees = -70.0f;
    positionXYZ = glm::vec3(-3.6f, 0.5f, 5.0f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DOG_LEG");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

    /* FRONT RIGHT LEG (box) */
    SetShaderMaterial("MAT_LUNA_LEGS");

    scaleXYZ = glm::vec3(0.35f, 2.3f, 0.35f);
    XrotationDegrees = -15.0f;
    YrotationDegrees = 20.0f;
    ZrotationDegrees = -70.0f;
    positionXYZ = glm::vec3(-5.0f, 0.5f, 4.4f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DOG_LEG");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

    /* BACK LEFT LEG (box) */
    SetShaderMaterial("MAT_LUNA_LEGS");

    scaleXYZ = glm::vec3(0.35f, 2.3f, 0.35f);
    XrotationDegrees = -15.0f;
    YrotationDegrees = 45.0f;
    ZrotationDegrees = -70.0f;
    positionXYZ = glm::vec3(1.6f, 0.55f, 5.4f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DOG_LEG");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

    /* BACK RIGHT LEG (box) */
    SetShaderMaterial("MAT_LUNA_LEGS");

    scaleXYZ = glm::vec3(0.35f, 2.3f, 0.35f);
    XrotationDegrees = -15.0f;
    YrotationDegrees = 45.0f;
    ZrotationDegrees = -70.0f;
    positionXYZ = glm::vec3(1.3f, 0.55f, 4.8f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DOG_LEG");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

    /* TAIL (box, extended and attached to body) */
    scaleXYZ = glm::vec3(2.5f, 0.35f, 0.35f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = -15.0f;
    ZrotationDegrees = -15.0f;  // slight angle
    positionXYZ = glm::vec3(5.0f, 0.7f, 4.3f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DOG_TAIL");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

    /* Rug (box with actual thickness sitting on the floor) */
    SetShaderMaterial("MAT_RUG");

    scaleXYZ = glm::vec3(13.0f, 0.10f, 7.0f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    // Lift by half the thickness so bottom touches the floor
    positionXYZ = glm::vec3(0.0f, 0.10f, 4.0f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("GREEN_RUG");
    // use UV tiling for rug
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

/* CHIRO CABINET (roman base, roman top, 4 corner columns, glass front) */

// Cabinet placement
    glm::vec3 cabPos = glm::vec3(0.0f, 0.0f, -7.5f);

    // Cabinet dimensions
    float cabWidth = 8.0f;
    float cabDepth = 8.0f;
    float cabHeight = 16.0f;

    // Base and top heights
    float baseH = 0.60f;
    float topH = 0.55f;

    // Corner column thickness
    float colW = 0.20f;
    float colD = 0.20f;

    // Inner opening space
    float innerW = cabWidth - (colW * 2.0f);
    float innerH = cabHeight - baseH - topH;
    float innerD = cabDepth - (colD * 2.0f);

    // -------------------------
    // BASE (roman style base)
    // -------------------------
    scaleXYZ = glm::vec3(cabWidth + 0.4f, baseH, cabDepth + 0.4f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = cabPos + glm::vec3(0.0f, baseH * 0.5f, 0.0f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderMaterial("MAT_CABINET_WOOD");
    SetShaderColor(0.75f, 0.62f, 0.45f, 1.0f);
    // No texture for cabinet wood
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

    // -------------------------
    // TOP (roman style cap)
    // -------------------------
    scaleXYZ = glm::vec3(cabWidth + 0.5f, topH, cabDepth + 0.5f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = cabPos + glm::vec3(0.0f, baseH + innerH + topH * 0.5f, 0.0f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderMaterial("MAT_CABINET_WOOD");
    SetShaderColor(0.75f, 0.62f, 0.45f, 1.0f);
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

    // -------------------------
    // BACK PANEL (thin)
    // -------------------------
    scaleXYZ = glm::vec3(cabWidth, innerH, 0.08f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = cabPos + glm::vec3(0.0f, baseH + innerH * 0.5f, -(cabDepth * 0.5f) + 0.04f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderMaterial("MAT_CABINET_WOOD");
    SetShaderColor(0.70f, 0.58f, 0.42f, 1.0f);
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

    // -------------------------
    // CORNER COLUMNS (4 tall skinny)
    // -------------------------

    // FRONT LEFT COLUMN
    scaleXYZ = glm::vec3(colW, innerH, colD);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = cabPos + glm::vec3(-(cabWidth * 0.5f) + colW * 0.5f, baseH + innerH * 0.5f, (cabDepth * 0.5f) - colD * 0.5f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderMaterial("MAT_CABINET_WOOD");
    SetShaderColor(0.78f, 0.66f, 0.48f, 1.0f);
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

    // FRONT RIGHT COLUMN
    scaleXYZ = glm::vec3(colW, innerH, colD);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = cabPos + glm::vec3((cabWidth * 0.5f) - colW * 0.5f, baseH + innerH * 0.5f, (cabDepth * 0.5f) - colD * 0.5f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderMaterial("MAT_CABINET_WOOD");
    SetShaderColor(0.78f, 0.66f, 0.48f, 1.0f);
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

    // BACK LEFT COLUMN
    scaleXYZ = glm::vec3(colW, innerH, colD);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = cabPos + glm::vec3(-(cabWidth * 0.5f) + colW * 0.5f, baseH + innerH * 0.5f, -(cabDepth * 0.5f) + colD * 0.5f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderMaterial("MAT_CABINET_WOOD");
    SetShaderColor(0.78f, 0.66f, 0.48f, 1.0f);
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

    // BACK RIGHT COLUMN
    scaleXYZ = glm::vec3(colW, innerH, colD);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = cabPos + glm::vec3((cabWidth * 0.5f) - colW * 0.5f, baseH + innerH * 0.5f, -(cabDepth * 0.5f) + colD * 0.5f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderMaterial("MAT_CABINET_WOOD");
    SetShaderColor(0.78f, 0.66f, 0.48f, 1.0f);
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

    // -------------------------
    // SHELVES (inside cabinet) - 3 shelves
    // -------------------------

    // Shelf thickness
    float shelfH = 0.12f;

    // Shelf width and depth fit inside the columns and side panels
    float shelfW = innerW - 0.10f;
    float shelfD = innerD - 0.20f;   // leave room for glass

    // Shelf Y positions (world space, includes cabPos)
    float shelfY1 = cabPos.y + baseH + (innerH * 0.25f);
    float shelfY2 = cabPos.y + baseH + (innerH * 0.50f);
    float shelfY3 = cabPos.y + baseH + (innerH * 0.75f);

    // Common rotation
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;

    // Use wood material for shelves
    SetShaderMaterial("MAT_CABINET_WOOD");
    SetShaderColor(0.72f, 0.60f, 0.44f, 1.0f);
    SetTextureUVScale(1.0f, 1.0f);

    // Shelf 1
    scaleXYZ = glm::vec3(shelfW, shelfH, shelfD);
    positionXYZ = glm::vec3(cabPos.x, shelfY1, cabPos.z - 0.10f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
    m_basicMeshes->DrawBoxMesh();

    // Shelf 2
    scaleXYZ = glm::vec3(shelfW, shelfH, shelfD);
    positionXYZ = glm::vec3(cabPos.x, shelfY2, cabPos.z - 0.10f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
    m_basicMeshes->DrawBoxMesh();

    // Shelf 3
    scaleXYZ = glm::vec3(shelfW, shelfH, shelfD);
    positionXYZ = glm::vec3(cabPos.x, shelfY3, cabPos.z - 0.10f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
    m_basicMeshes->DrawBoxMesh();


    // -------------------------
    // DISHES
    // -------------------------

    SetShaderMaterial("MAT_CERAMIC");
    SetShaderColor(0.95f, 0.95f, 0.95f, 1.0f);
    SetTextureUVScale(1.0f, 1.0f);

    float dishZ = cabPos.z + (cabDepth * 0.02f);

    /* Pull dishes inward so bigger plates do not hit the cabinet columns */
    float dishXLeft = cabPos.x - (cabWidth * 0.16f);
    float dishXCenter = cabPos.x;
    float dishXRight = cabPos.x + (cabWidth * 0.16f);

    /* Lift values to keep everything sitting ON the shelf */
    float shelfTop = (shelfH * 0.5f);
    float plateRadius = 0.80f;
    float plateThick = 0.05f;
    float plateLiftY = shelfTop + (plateThick * 0.5f) + 0.03f;

    float bowlRadiusOuter = 0.55f;
    float bowlRadiusInner = 0.46f;
    float bowlHeightOuter = 0.28f;
    float bowlHeightInner = 0.34f;
    float bowlLiftY = shelfTop + (bowlHeightOuter * 0.5f) + 0.05f;
    float cavityDrop = 0.03f;
    float baseRingH = 0.05f;

    /* =========================
       SHELF 1 DISHES
    ========================= */

    /* Plate LEFT (flat sphere) */
    SetShaderMaterial("MAT_CERAMIC");

    scaleXYZ = glm::vec3(plateRadius, plateThick, plateRadius);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 10.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXLeft, shelfY1 + plateLiftY, dishZ + 1.0f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawSphereMesh();

    /* Bowl CENTER - base ring */
    SetShaderMaterial("MAT_CERAMIC");
 
    scaleXYZ = glm::vec3(bowlRadiusOuter * 1.05f, baseRingH, bowlRadiusOuter * 1.05f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXCenter, shelfY1 + shelfTop + (baseRingH * 0.5f) + 0.02f, dishZ);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawCylinderMesh();

    /* Bowl CENTER - outer wall */
    SetShaderMaterial("MAT_CERAMIC");

    scaleXYZ = glm::vec3(bowlRadiusOuter, bowlHeightOuter, bowlRadiusOuter);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXCenter, shelfY1 + bowlLiftY, dishZ);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawCylinderMesh();

    /* Bowl CENTER - inner cavity */
    SetShaderMaterial("MAT_CERAMIC");
   
    scaleXYZ = glm::vec3(bowlRadiusInner, bowlHeightInner, bowlRadiusInner);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXCenter, (shelfY1 + bowlLiftY) - cavityDrop, dishZ);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawCylinderMesh();

    /* Plate RIGHT (flat sphere) */
    SetShaderMaterial("MAT_CERAMIC");

    scaleXYZ = glm::vec3(plateRadius, plateThick, plateRadius);
    XrotationDegrees = 0.0f;
    YrotationDegrees = -12.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXRight, shelfY1 + plateLiftY, dishZ + 1.0f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawSphereMesh();

    /* =========================
       SHELF 2 DISHES
    ========================= */

    /* Bowl LEFT - base ring */
    SetShaderMaterial("MAT_CERAMIC");
 
    scaleXYZ = glm::vec3(bowlRadiusOuter * 1.05f, baseRingH, bowlRadiusOuter * 1.05f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 6.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXLeft, shelfY2 + shelfTop + (baseRingH * 0.5f) + 0.02f, dishZ + 1.0f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawCylinderMesh();

    /* Bowl LEFT - outer wall */
    SetShaderMaterial("MAT_CERAMIC");
  
    scaleXYZ = glm::vec3(bowlRadiusOuter, bowlHeightOuter, bowlRadiusOuter);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 6.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXLeft, shelfY2 + bowlLiftY, dishZ + 1.0f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
    
    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawCylinderMesh();

    /* Bowl LEFT - inner cavity */
    SetShaderMaterial("MAT_CERAMIC");
 
    scaleXYZ = glm::vec3(bowlRadiusInner, bowlHeightInner, bowlRadiusInner);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 6.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXLeft, (shelfY2 + bowlLiftY) - cavityDrop, dishZ + 1.0f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawCylinderMesh();

    /* Plate CENTER (slightly smaller) */
    SetShaderMaterial("MAT_CERAMIC");

    scaleXYZ = glm::vec3(plateRadius * 0.92f, plateThick, plateRadius * 0.92f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 18.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXCenter, shelfY2 + plateLiftY, dishZ);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawSphereMesh();

    /* Bowl RIGHT - base ring */
    SetShaderMaterial("MAT_CERAMIC");
  
    scaleXYZ = glm::vec3(bowlRadiusOuter * 1.05f, baseRingH, bowlRadiusOuter * 1.05f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = -8.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXRight, shelfY2 + shelfTop + (baseRingH * 0.5f) + 0.02f, dishZ + 1.0f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawCylinderMesh();

    /* Bowl RIGHT - outer wall */
    SetShaderMaterial("MAT_CERAMIC");
    
    scaleXYZ = glm::vec3(bowlRadiusOuter, bowlHeightOuter, bowlRadiusOuter);
    XrotationDegrees = 0.0f;
    YrotationDegrees = -8.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXRight, shelfY2 + bowlLiftY, dishZ + 1.0f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawCylinderMesh();

    /* Bowl RIGHT - inner cavity */
    SetShaderMaterial("MAT_CERAMIC");

    scaleXYZ = glm::vec3(bowlRadiusInner, bowlHeightInner, bowlRadiusInner);
    XrotationDegrees = 0.0f;
    YrotationDegrees = -8.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXRight, (shelfY2 + bowlLiftY) - cavityDrop, dishZ + 1.0f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawCylinderMesh();

    /* =========================
       SHELF 3 DISHES
    ========================= */

    /* Plate CENTER (largest) */
    SetShaderMaterial("MAT_CERAMIC");

    scaleXYZ = glm::vec3(plateRadius * 1.05f, plateThick, plateRadius * 1.05f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = -10.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXCenter, shelfY3 + plateLiftY, dishZ);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
    
    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawSphereMesh();

    /* Bowl LEFT */
    SetShaderMaterial("MAT_CERAMIC");

    scaleXYZ = glm::vec3(bowlRadiusOuter, bowlHeightOuter, bowlRadiusOuter);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXLeft, shelfY3 + bowlLiftY, dishZ);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawCylinderMesh();

    SetShaderMaterial("MAT_CERAMIC");

    scaleXYZ = glm::vec3(bowlRadiusInner, bowlHeightInner, bowlRadiusInner);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXLeft, (shelfY3 + bowlLiftY) - cavityDrop, dishZ);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawCylinderMesh();

    /* Bowl RIGHT */
    SetShaderMaterial("MAT_CERAMIC");
    
    scaleXYZ = glm::vec3(bowlRadiusOuter, bowlHeightOuter, bowlRadiusOuter);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXRight, shelfY3 + bowlLiftY, dishZ);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawCylinderMesh();

    SetShaderMaterial("MAT_CERAMIC");
  
    scaleXYZ = glm::vec3(bowlRadiusInner, bowlHeightInner, bowlRadiusInner);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(dishXRight, (shelfY3 + bowlLiftY) - cavityDrop, dishZ);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("DISHES");
    SetTextureUVScale(2.0f, 2.0f);

    m_basicMeshes->DrawCylinderMesh();

    // -------------------------
    // GLASS FRONT (thin box)
    // -------------------------

    scaleXYZ = glm::vec3(innerW, innerH, 0.03f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    // Slight offset toward the camera side to avoid z-fighting with columns
    positionXYZ = cabPos + glm::vec3(0.0f, baseH + innerH * 0.5f, (cabDepth * 0.5f) - 0.015f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderMaterial("MAT_CABINET_GLASS");
    SetShaderColor(0.85f, 0.92f, 1.00f, 0.15f);
    // No texture for glass
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

    // -------------------------
    // LEFT SIDE PANEL (thin)
    // -------------------------
    scaleXYZ = glm::vec3(0.03f, innerH, cabDepth);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = cabPos + glm::vec3(-(cabWidth * 0.5f) + 0.04f, baseH + innerH * 0.5f, 0.0f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderMaterial("MAT_CABINET_GLASS");
    SetShaderColor(0.85f, 0.92f, 1.00f, 0.15f);
    // No texture for glass
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();

    // -------------------------
    // RIGHT SIDE PANEL (thin)
    // -------------------------
    scaleXYZ = glm::vec3(0.03f, innerH, cabDepth);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = cabPos + glm::vec3((cabWidth * 0.5f) - 0.04f, baseH + innerH * 0.5f, 0.0f);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderMaterial("MAT_CABINET_GLASS");
    SetShaderColor(0.85f, 0.92f, 1.00f, 0.15f);
    // No texture for glass
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawBoxMesh();


	// ----------------------------
	// Plants (left and right of cabinet)
	// ----------------------------
    
    // Placement relative to cabinet
    float plantOffsetX = (cabWidth * 0.5f) + 2.5f;   // distance from cabinet sides
    float plantZ = cabPos.z + (cabDepth * 0.05f);    // slightly forward from cabinet center
    float plantBaseY = 0.0f;                         // floor level

    // 4x scale factor (big plants)
    float s4 = 4.0f;

    // Pot size (tan ceramic)
    float potRadius = 0.45f * s4;
    float potHeight = 0.65f * s4;

    // Trunk size (brown cylinder)
    float trunkRadius = 0.04f * s4;
    float trunkHeight = 1.60f * s4;                  // tall trunk

    // Foliage spheres (green)
    float ballR1 = 0.40f * s4;   // bottom
    float ballR2 = 0.32f * s4;   // middle
    float ballR3 = 0.20 * s4;   // top

    // Vertical layout helpers
    float potTopY = plantBaseY + potHeight;
    float trunkCenterY = potTopY + (trunkHeight * 0.5f);
    float trunkTopY = potTopY + trunkHeight;

    // =========================================================
    // LEFT PLANT
    // =========================================================

    // Flower Pot (tan ceramic)
    SetShaderMaterial("MAT_CABINET_WOOD");

    scaleXYZ = glm::vec3(potRadius, potHeight, potRadius);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(cabPos.x - plantOffsetX, plantBaseY + (potHeight * 0.5f), plantZ);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(0.82f, 0.72f, 0.55f, 1.0f);
    SetShaderTexture("POT");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawCylinderMesh();

    // TRUNK (single tall cylinder)
    SetShaderMaterial("MAT_PLANT");

    scaleXYZ = glm::vec3(trunkRadius, trunkHeight, trunkRadius);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(cabPos.x - plantOffsetX, trunkCenterY, plantZ);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(0.85f, 0.80f, 0.70f, 1.0f);
    SetShaderTexture("WOOD");
    SetTextureUVScale(2.0f, 8.0f);

    m_basicMeshes->DrawCylinderMesh();

    // SPHERE 1 (bottom foliage)
    SetShaderMaterial("MAT_PLANT");
    
    scaleXYZ = glm::vec3(ballR1, ballR1, ballR1);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(cabPos.x - plantOffsetX, potTopY + (trunkHeight * 0.50f), plantZ);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("LEAVES");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawSphereMesh();

    // SPHERE 2 (middle foliage)
    SetShaderMaterial("MAT_PLANT");

    scaleXYZ = glm::vec3(ballR2, ballR2, ballR2);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(cabPos.x - plantOffsetX, potTopY + (trunkHeight * 1.05f), plantZ);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("LEAVES");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawSphereMesh();

    // SPHERE 3 (top foliage)
    SetShaderMaterial("MAT_PLANT");

    scaleXYZ = glm::vec3(ballR3, ballR3, ballR3);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(cabPos.x - plantOffsetX, potTopY + (trunkHeight * 1.50f), plantZ);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("LEAVES");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawSphereMesh();


    // =========================================================
    // RIGHT PLANT (mirror X)
    // =========================================================

    // Flower Pot (tan ceramic)
    SetShaderMaterial("MAT_CABINET_WOOD");

    scaleXYZ = glm::vec3(potRadius, potHeight, potRadius);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(cabPos.x + plantOffsetX, plantBaseY + (potHeight * 0.5f), plantZ);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
    
    SetShaderColor(0.82f, 0.72f, 0.55f, 1.0f);
    SetShaderTexture("POT");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawCylinderMesh();

    // TRUNK (single tall cylinder)
    SetShaderMaterial("MAT_PLANT");

    scaleXYZ = glm::vec3(trunkRadius, trunkHeight, trunkRadius);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(cabPos.x + plantOffsetX, trunkCenterY, plantZ);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(0.85f, 0.80f, 0.70f, 1.0f);
    SetShaderTexture("WOOD");
    SetTextureUVScale(2.0f, 6.0f);

    m_basicMeshes->DrawCylinderMesh();

    // SPHERE 1
    SetShaderMaterial("MAT_PLANT");
    
    scaleXYZ = glm::vec3(ballR1, ballR1, ballR1);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(cabPos.x + plantOffsetX, potTopY + (trunkHeight * 0.50f), plantZ);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("LEAVES");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawSphereMesh();

    // SPHERE 2
    SetShaderMaterial("MAT_PLANT");
    
    scaleXYZ = glm::vec3(ballR2, ballR2, ballR2);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(cabPos.x + plantOffsetX, potTopY + (trunkHeight * 1.05f), plantZ);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("LEAVES");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawSphereMesh();

    // SPHERE 3
    SetShaderMaterial("MAT_PLANT");
    
    scaleXYZ = glm::vec3(ballR3, ballR3, ballR3);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(cabPos.x + plantOffsetX, potTopY + (trunkHeight * 1.50f), plantZ);

    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);
    SetShaderTexture("LEAVES");
    SetTextureUVScale(1.0f, 1.0f);

    m_basicMeshes->DrawSphereMesh();

}