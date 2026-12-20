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
SceneManager::SceneManager(ShaderManager* pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
	m_loadedTextures = 0;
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
		// Use mipmap filtering to reduce texture aliasing
		// when viewing objects from different distances.
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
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
		glDeleteTextures(1, &m_textureIDs[i].ID);
	}

	m_loadedTextures = 0;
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

	return(bFound);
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

/***********************************************************
 *  DrawMesh()
 *
 *  Draws the selected primitive mesh
 ***********************************************************/
void SceneManager::DrawMesh(MeshType mesh)
{
	switch (mesh)
	{
	case MeshType::Plane:
		m_basicMeshes->DrawPlaneMesh();
		break;

	case MeshType::Box:
		m_basicMeshes->DrawBoxMesh();
		break;

	case MeshType::Sphere:
		m_basicMeshes->DrawSphereMesh();
		break;

	case MeshType::Cylinder:
		m_basicMeshes->DrawCylinderMesh();
		break;

	case MeshType::Cone:
		m_basicMeshes->DrawConeMesh();
		break;

	case MeshType::Torus:
		m_basicMeshes->DrawTorusMesh();
		break;
	}
}

/***********************************************************
 *  DrawTexturedMesh()
 *
 *  Applies transformations, texture mapping, and material
 * properties before drawing a textured primitive
 ***********************************************************/
void SceneManager::DrawTexturedMesh(
	MeshType mesh,
	glm::vec3 scale,
	glm::vec3 rotation,
	glm::vec3 position,
	const std::string& textureTag,
	glm::vec2 uvScale,
	const std::string& materialTag)
{
	// Apply scale, rotation, and position
	SetTransformations(
		scale,
		rotation.x,
		rotation.y,
		rotation.z,
		position);

	// Apply texture and UV mapping
	SetShaderTexture(textureTag);
	SetTextureUVScale(uvScale.x, uvScale.y);

	// Apply surface material and render the mesh
	SetShaderMaterial(materialTag);
	DrawMesh(mesh);
}

/***********************************************************
 *  DrawColoredMesh()
 *
 *  Applies transformations, solid color, and material
 * properties before drawing a primitive.
 ***********************************************************/
void SceneManager::DrawColoredMesh(
	MeshType mesh,
	glm::vec3 scale,
	glm::vec3 rotation,
	glm::vec3 position,
	glm::vec4 color,
	const std::string& materialTag)
{
	// Apply scale, rotation, and position
	SetTransformations(
		scale,
		rotation.x,
		rotation.y,
		rotation.z,
		position);

	// Apply the solid color
	SetShaderColor(
		color.r,
		color.g,
		color.b,
		color.a);

	// Apply surface material and render the mesh
	SetShaderMaterial(materialTag);
	DrawMesh(mesh);
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/

/***********************************************************
 *  DefineObjectMaterials()
 *
 *  Defines how the surfaces in the scene respond to the light
 ***********************************************************/
void SceneManager::DefineObjectMaterials()
{
	// Wood material for the shelf
	OBJECT_MATERIAL woodMaterial;
	woodMaterial.ambientStrength = 0.08f;
	woodMaterial.ambientColor = glm::vec3(1.0f);
	woodMaterial.diffuseColor = glm::vec3(0.50f);
	woodMaterial.specularColor = glm::vec3(0.40f);
	woodMaterial.shininess = 0.50f;
	woodMaterial.tag = "wood";

	m_objectMaterials.push_back(woodMaterial);

	// Soft fabric material for Bingo & Bluey's body
	OBJECT_MATERIAL fabricMaterial;
	fabricMaterial.ambientStrength = 0.10f;
	fabricMaterial.ambientColor = glm::vec3(1.0f);
	fabricMaterial.diffuseColor = glm::vec3(0.20f);
	fabricMaterial.specularColor = glm::vec3(0.08f);
	fabricMaterial.shininess = 0.10f;
	fabricMaterial.tag = "fabric";

	m_objectMaterials.push_back(fabricMaterial);

	// Smooth material for Bingo & Bluey's eyes and nose
	OBJECT_MATERIAL plasticMaterial;
	plasticMaterial.ambientStrength = 0.08f;
	plasticMaterial.ambientColor = glm::vec3(1.0f);
	plasticMaterial.diffuseColor = glm::vec3(0.50f);
	plasticMaterial.specularColor = glm::vec3(0.80f);
	plasticMaterial.shininess = 0.80f;
	plasticMaterial.tag = "plastic";

	m_objectMaterials.push_back(plasticMaterial);
}

/***********************************************************
 *  SetUpSceneLights()
 *
 *  Configures the lighting used to illuminate the scene
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	// Enable Phong lighting in the shader
	m_pShaderManager->setBoolValue(g_UseLightingName, true);

	// Position the primary light above and in front of the scene
	m_pShaderManager->setVec3Value(
		"lightSources[0].position", -3.0f, 8.0f, 6.0f);

	// Provide soft ambient illumination
	m_pShaderManager->setVec3Value(
		"lightSources[0].ambientColor", 0.15f, 0.15f, 0.15f);

	// Configure the diffuse and specular light colors
	m_pShaderManager->setVec3Value(
		"lightSources[0].diffuseColor", 1.5f, 1.5f, 1.5f);

	m_pShaderManager->setVec3Value(
		"lightSources[0].specularColor", 1.0f, 1.0f, 1.0f);

	// Control the reflected highlights
	m_pShaderManager->setFloatValue(
		"lightSources[0].focalStrength", 32.0f);

	m_pShaderManager->setFloatValue(
		"lightSources[0].specularIntensity", 0.5f);

	// Secondary cool-blue light for back illumination
	m_pShaderManager->setVec3Value(
		"lightSources[1].position",
		glm::vec3(7.0f, 5.0f, -3.0f));

	m_pShaderManager->setVec3Value(
		"lightSources[1].ambientColor",
		glm::vec3(0.03f, 0.04f, 0.05f));

	m_pShaderManager->setVec3Value(
		"lightSources[1].diffuseColor",
		glm::vec3(0.05f, 0.15f, 1.8f));

	m_pShaderManager->setVec3Value(
		"lightSources[1].specularColor",
		glm::vec3(0.10f, 0.10f, 0.15f));

	m_pShaderManager->setFloatValue(
		"lightSources[1].focalStrength", 32.0f);

	m_pShaderManager->setFloatValue(
		"lightSources[1].specularIntensity", 0.10f);

	// Pink accent light for rear illumination and color contrast
	m_pShaderManager->setVec3Value(
		"lightSources[2].position", 0.0f, 5.0f, -4.0f);

	m_pShaderManager->setVec3Value(
		"lightSources[2].ambientColor", 0.05f, 0.01f, 0.03f);

	m_pShaderManager->setVec3Value(
		"lightSources[2].diffuseColor", 1.5f, 0.15f, 0.65f);

	m_pShaderManager->setVec3Value(
		"lightSources[2].specularColor", 0.05f, 0.1f, 0.3f);

	m_pShaderManager->setFloatValue(
		"lightSources[2].focalStrength", 32.0f);

	m_pShaderManager->setFloatValue(
		"lightSources[2].specularIntensity", 0.15f);



	// Initialize unused light sources to prevent undefined lighting calculations
	for (int i = 3; i < 4; i++)
	{
		std::string light =
			"lightSources[" + std::to_string(i) + "].";

		m_pShaderManager->setVec3Value(
			(light + "position").c_str(),
			0.0f, 10.0f, 10.0f);

		m_pShaderManager->setVec3Value(
			(light + "ambientColor").c_str(),
			0.0f, 0.0f, 0.0f);

		m_pShaderManager->setVec3Value(
			(light + "diffuseColor").c_str(),
			0.0f, 0.0f, 0.0f);

		m_pShaderManager->setVec3Value(
			(light + "specularColor").c_str(),
			0.0f, 0.0f, 0.0f);

		m_pShaderManager->setFloatValue(
			(light + "focalStrength").c_str(), 32.0f);

		m_pShaderManager->setFloatValue(
			(light + "specularIntensity").c_str(), 0.0f);
	}
}

/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D scene

	// Load Bingo's fabric textures into memory.
	CreateGLTexture("textures/bingo_orange.jpg", "orangeFabric");
	CreateGLTexture("textures/bingo_cream.jpg", "creamFabric");

	// Load wooden shelf texture
	CreateGLTexture("textures/shelf_wood.jpg", "shelfWood");

	// Load Bluey's fabric textures
	CreateGLTexture("textures/bluey_blue.jpg", "blueFabric");
	CreateGLTexture("textures/bluey_lightblue.jpg", "lightBlueFabric");

	// Bind the loaded textures to OpenGL texture slots.
	BindGLTextures();

	// Initialize the surface materials
	DefineObjectMaterials();

	// Configure and enable scene lighting
	SetupSceneLights();

	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadConeMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadSphereMesh();
	m_basicMeshes->LoadTorusMesh();
}

/***********************************************************
 *  DrawShelf()
 *
 * Renders the wooden shelf using a textured plane
 * with a reflective wood material
 ***********************************************************/
void SceneManager::DrawShelf()
{
	DrawTexturedMesh(
		MeshType::Plane,
		glm::vec3(20.f, 1.0f, 5.0f),
		glm::vec3(0.0f),
		glm::vec3(0.0f, 0.0f, 0.0f),
		"shelfWood",
		glm::vec2(4.0f, 2.0f),
		"wood");
}

/***********************************************************
 *  DrawBody()
 *
 *  Renders the character's body and belly using textured
 * spheres. The offset controls the character's location
 * within the scene.
 ***********************************************************/
void SceneManager::DrawBody(
	glm::vec3 offset,
	const std::string& primaryTexture,
	const std::string& accentTexture)
{
	// Draw the orange fabric body
	DrawTexturedMesh(
		MeshType::Sphere,
		glm::vec3(1.5f, 2.0f, 1.0f),
		glm::vec3(0.0f),
		glm::vec3(0.0f, 2.0f, 0.0f) + offset,
		primaryTexture,
		glm::vec2(2.0f, 2.0f),
		"fabric");

	// Draw the contrasting belly patch
	DrawTexturedMesh(
		MeshType::Sphere,
		glm::vec3(1.05f, 1.35f, 0.25f),
		glm::vec3(0.0f),
		glm::vec3(0.0f, 1.9f, 0.95f) + offset,
		accentTexture,
		glm::vec2(2.0f, 2.0f),
		"fabric");
}

/***********************************************************
 *  DrawHead()
 *
 *  Renders the character's head, muzzle, nose, ears,
 * eyes, and pupils relative to the character's position.
 ***********************************************************/
void SceneManager::DrawHead(
	glm::vec3 offset,
	const std::string& primaryTexture,
	const std::string& accentTexture,
	glm::vec4 noseColor)
{
	// Draw the primary fabric head
	DrawTexturedMesh(
		MeshType::Sphere,
		glm::vec3(1.35f, 1.3f, 1.0f),
		glm::vec3(0.0f),
		glm::vec3(0.0f, 4.0f, 0.0f) + offset,
		primaryTexture,
		glm::vec2(2.0f, 2.0f),
		"fabric");

	// Draw the accent-colored muzzle
	DrawTexturedMesh(
		MeshType::Sphere,
		glm::vec3(0.85f, 0.65f, 0.55f),
		glm::vec3(0.0f),
		glm::vec3(0.0f, 3.85f, 0.85f) + offset,
		accentTexture,
		glm::vec2(1.0f),
		"fabric");

	// Draw the dark brown nose
	DrawColoredMesh(
		MeshType::Sphere,
		glm::vec3(0.38f, 0.22f, 0.20f),
		glm::vec3(0.0f),
		glm::vec3(0.0f, 4.15f, 1.35f) + offset,
		noseColor,
		"plastic");

	// Draw the left ear
	DrawTexturedMesh(
		MeshType::Cone,
		glm::vec3(0.40f, 1.2f, 0.35f),
		glm::vec3(0.0f),
		glm::vec3(-0.65f, 4.85f, 0.0f) + offset,
		primaryTexture,
		glm::vec2(1.0f),
		"fabric");

	// Draw the right ear
	DrawTexturedMesh(
		MeshType::Cone,
		glm::vec3(0.40f, 1.2f, 0.35f),
		glm::vec3(0.0f),
		glm::vec3(0.65f, 4.85f, 0.0f) + offset,
		primaryTexture,
		glm::vec2(1.0f),
		"fabric");

	// Draw the white portion of the left eye
	DrawColoredMesh(
		MeshType::Sphere,
		glm::vec3(0.30f, 0.38f, 0.15f),
		glm::vec3(0.0f),
		glm::vec3(-0.55f, 4.35f, 0.90f) + offset,
		glm::vec4(1.0f),
		"plastic");

	// Draw the left pupil
	DrawColoredMesh(
		MeshType::Sphere,
		glm::vec3(0.12f, 0.18f, 0.08f),
		glm::vec3(0.0f),
		glm::vec3(-0.50f, 4.35f, 1.05f) + offset,
		glm::vec4(0.05f, 0.05f, 0.05f, 1.0f),
		"plastic");

	// Draw the white portion of the right eye
	DrawColoredMesh(
		MeshType::Sphere,
		glm::vec3(0.30f, 0.38f, 0.15f),
		glm::vec3(0.0f),
		glm::vec3(0.55f, 4.35f, 0.90f) + offset,
		glm::vec4(1.0f),
		"plastic");

	// Draw the right pupil
	DrawColoredMesh(
		MeshType::Sphere,
		glm::vec3(0.12f, 0.18f, 0.08f),
		glm::vec3(0.0f),
		glm::vec3(0.50f, 4.35f, 1.05f) + offset,
		glm::vec4(0.05f, 0.05f, 0.05f, 1.0f),
		"plastic");
}

/***********************************************************
 *  DrawLimbs()
 *
 *  Renders the character's arms, paws, legs, and feet
 * A loop draws matching limbs on both sides of the body,
 * reducing repeated code
 ***********************************************************/
void SceneManager::DrawLimbs(
	glm::vec3 offset,
	const std::string& primaryTexture,
	const std::string& accentTexture)
{
	// Draw the left (-1) and right (1) sides
	for (int side = -1; side <= 1; side += 2)
	{
		// Draw the orange fabric arm
		DrawTexturedMesh(
			MeshType::Cylinder,
			glm::vec3(0.25f, 1.5f, 0.25f),
			glm::vec3(0.0f, 0.0f, -135.0f * side),
			glm::vec3(1.35f * side, 2.6f, 0.3f) + offset,
			primaryTexture,
			glm::vec2(1.0f, 2.0f),
			"fabric");

		// Draw the cream-colored paw
		DrawTexturedMesh(
			MeshType::Sphere,
			glm::vec3(0.42f, 0.42f, 0.35f),
			glm::vec3(0.0f),
			glm::vec3(2.35f * side, 1.65f, 0.3f) + offset,
			accentTexture,
			glm::vec2(1.0f),
			"fabric");

		// Draw the orange fabric leg
		DrawTexturedMesh(
			MeshType::Cylinder,
			glm::vec3(0.35f, 1.0f, 0.35f),
			glm::vec3(-35.0f, 0.0f, -160.0f * side),
			glm::vec3(0.65f * side, 1.0f, 0.55f) + offset,
			primaryTexture,
			glm::vec2(1.0f),
			"fabric");

		// Draw the cream-colored foot
		DrawTexturedMesh(
			MeshType::Sphere,
			glm::vec3(0.45f, 0.35f, 0.50f),
			glm::vec3(0.0f),
			glm::vec3(1.0f * side, 0.35f, 1.15f) + offset,
			accentTexture,
			glm::vec2(1.0f),
			"fabric");
	}
}

/***********************************************************
 *  DrawBingo()
 *
 *  Renders Bingo using orange and cream fabric textures
 *  and a dark brown nose
 ***********************************************************/
void SceneManager::DrawBingo(glm::vec3 offset)
{
	DrawBody(
		offset,
		"orangeFabric",
		"creamFabric");

	DrawHead(
		offset,
		"orangeFabric",
		"creamFabric",
		glm::vec4(0.28f, 0.13f, 0.10f, 1.0f));

	DrawLimbs(
		offset,
		"orangeFabric",
		"creamFabric");
}

/***********************************************************
 *  DrawBluey()
 *
 *  Renders Bluey using blue and light blue fabric textures
 *  and a dark blue nose
 ***********************************************************/
void SceneManager::DrawBluey(glm::vec3 offset)
{
	DrawBody(
		offset,
		"blueFabric",
		"lightBlueFabric");

	DrawHead(
		offset,
		"blueFabric",
		"lightBlueFabric",
		glm::vec4(0.05f, 0.10f, 0.20f, 1.0f));

	DrawLimbs(
		offset,
		"blueFabric",
		"lightBlueFabric");
}

/***********************************************************
 *  DrawLamb()
 *
 *  Renders the stuffed lamb using textured
 *	and colored primitive meshes
 ***********************************************************/
void SceneManager::DrawLamb(glm::vec3 offset)
{
	// Draw the fluffy wool body
	DrawTexturedMesh(
		MeshType::Sphere,
		glm::vec3(1.15f, 1.55f, 0.95f),
		glm::vec3(0.0f),
		glm::vec3(0.0f, 1.55f, 0.0f) + offset,
		"creamFabric",
		glm::vec2(2.0f, 2.0f),
		"fabric");

	// Draw the fluffy wool head
	DrawTexturedMesh(
		MeshType::Sphere,
		glm::vec3(1.35f, 1.25f, 1.05f),
		glm::vec3(0.0f),
		glm::vec3(0.0f, 3.55f, 0.0f) + offset,
		"creamFabric",
		glm::vec2(2.0f, 2.0f),
		"fabric");

	// Draw the smooth white face
	DrawColoredMesh(
		MeshType::Sphere,
		glm::vec3(1.05f, 0.85f, 0.45f),
		glm::vec3(0.0f),
		glm::vec3(0.0f, 3.25f, 0.85f) + offset,
		glm::vec4(0.98f, 0.97f, 0.94f, 1.0f),
		"fabric");

	// Draw the floppy ears on both sides of the head
	for (int side = -1; side <= 1; side += 2)
	{
		DrawTexturedMesh(
			MeshType::Sphere,
			glm::vec3(0.95f, 0.32f, 0.40f),
			glm::vec3(0.0f, 0.0f, -20.0f * side),
			glm::vec3(1.45f * side, 3.85f, 0.0f) + offset,
			"creamFabric",
			glm::vec2(1.0f),
			"fabric");
	}

	// Draw the lamb's arms, legs, and feet
	for (int side = -1; side <= 1; side += 2)
	{
		// Draw the short wool-covered arms
		DrawTexturedMesh(
			MeshType::Sphere,
			glm::vec3(0.38f, 0.85f, 0.40f),
			glm::vec3(0.0f, 0.0f, 15.0f * side),
			glm::vec3(1.0f * side, 1.55f, 0.25f) + offset,
			"creamFabric",
			glm::vec2(1.0f),
			"fabric");

		// Draw the rounded wool-covered legs
		DrawTexturedMesh(
			MeshType::Sphere,
			glm::vec3(0.45f, 0.65f, 0.50f),
			glm::vec3(0.0f),
			glm::vec3(0.55f * side, 0.70f, 0.50f) + offset,
			"creamFabric",
			glm::vec2(1.0f),
			"fabric");

		// Draw the smooth white feet
		DrawColoredMesh(
			MeshType::Sphere,
			glm::vec3(0.55f, 0.35f, 0.65f),
			glm::vec3(0.0f),
			glm::vec3(0.65f * side, 0.35f, 1.0f) + offset,
			glm::vec4(0.98f, 0.97f, 0.94f, 1.0f),
			"fabric");
	}

	// Draw the lamb's small dark eyes
	for (int side = -1; side <= 1; side += 2)
	{
		DrawColoredMesh(
			MeshType::Sphere,
			glm::vec3(0.12f, 0.16f, 0.09f),
			glm::vec3(0.0f),
			glm::vec3(0.48 * side, 3.45, 1.24f) + offset,
			glm::vec4(0.08f, 0.06f, 0.05f, 1.0f),
			"plastic");
	}

	// Draw the two angled stitches forming the nose
	for (int side = -1; side <= 1; side += 2)
	{
		DrawColoredMesh(
			MeshType::Sphere,
			glm::vec3(0.035f, 0.13f, 0.035f),
			glm::vec3(0.0f, 0.0f, -45.0f * side),
			glm::vec3(0.08f * side, 3.12f, 1.30f) + offset,
			glm::vec4(0.15f, 0.12f, 0.10f, 1.0f),
			"fabric");
	}

	// Draw the vertical stitch beneath the nose
	DrawColoredMesh(
		MeshType::Sphere,
		glm::vec3(0.035f, 0.13f, 0.035f),
		glm::vec3(0.0f),
		glm::vec3(0.0f, 2.93f, 1.27f) + offset,
		glm::vec4(0.15f, 0.12f, 0.10f, 1.0f),
		"fabric");
}

/***********************************************************
 *  DrawFishingPole()
 *
 *  Renders the fishing pole and attached hanging fish
 ***********************************************************/
void SceneManager::DrawFishingPole(glm::vec3 offset)
{
	// Draw the angled brown fishing pole
	DrawColoredMesh(
		MeshType::Cylinder,
		glm::vec3(0.10f, 4.50f, 0.10f),
		glm::vec3(0.0f, 0.0f, 15.0f),
		glm::vec3(0.0f, 0.50f, 0.0f) + offset,
		glm::vec4(0.45f, 0.20f, 0.10f, 1.0f),
		"wood");

	// Draw the rounded tip of the fishing pole
	DrawColoredMesh(
		MeshType::Sphere,
		glm::vec3(0.14f, 0.14f, 0.14f),
		glm::vec3(0.0f),
		glm::vec3(-1.16f, 4.85f, 0.0f) + offset,
		glm::vec4(0.45f, 0.20f, 0.10f, 1.0f),
		"wood");

	// Draw the fishing line
	DrawColoredMesh(
		MeshType::Cylinder,
		glm::vec3(0.018f, 3.30f, 0.018f),
		glm::vec3(0.0f, 0.0f, 8.0f),
		glm::vec3(-0.70f, 1.58f, 0.0f) + offset,
		glm::vec4(0.85f, 0.82f, 0.72f, 1.0f),
		"fabric");

	// Draw the yellow attachment ring
	DrawColoredMesh(
		MeshType::Torus,
		glm::vec3(0.25f, 0.32f, 0.25f),
		glm::vec3(0.0f),
		glm::vec3(-0.70f, 1.20f, 0.0f) + offset,
		glm::vec4(1.0f, 0.82f, 0.02f, 1.0f),
		"plastic");

	// Draw the rounded yellow fish body
	DrawColoredMesh(
		MeshType::Sphere,
		glm::vec3(0.43f, 0.50f, 0.38f),
		glm::vec3(0.0f),
		glm::vec3(-0.70f, 0.50f, 0.0f) + offset,
		glm::vec4(1.0f, 0.82f, 0.02f, 1.0f),
		"plastic");

	// Draw the blue side circular details
	for (int side = -1; side <= 1; side += 2)
	{
		DrawColoredMesh(
			MeshType::Sphere,
			glm::vec3(0.13f, 0.18f, 0.18f),
			glm::vec3(0.0f),
			glm::vec3(-0.70f + (0.38f * side), 0.55f, 0.12f) + offset,
			glm::vec4(0.02f, 0.45f, 0.90f, 1.0f),
			"plastic");
	}
}

/***********************************************************
 *  RenderScene()
 *
 *  Renders all completed objects in the 3D scene
 ***********************************************************/
void SceneManager::RenderScene()
{
	// Render wooden shelf
	DrawShelf();

	// Render Bluey on the left side of the shelf
	DrawBluey(glm::vec3(-4.5f, 0.0f, 0.0f));

	// Render the lamb in the center
	DrawLamb(glm::vec3(0.0f));

	// Render Bingo on the right side of the shelf
	DrawBingo(glm::vec3(4.5f, 0.0f, 0.0f));

	// Render the fishing pole between Bluey and the lamb
	DrawFishingPole(glm::vec3(-2.0f, 0.0f, 1.8f));
}