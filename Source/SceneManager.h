///////////////////////////////////////////////////////////////////////////////
// shadermanager.h
// ============
// manage the loading and rendering of 3D scenes
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "ShaderManager.h"
#include "ShapeMeshes.h"

#include <string>
#include <vector>

/***********************************************************
 *  SceneManager
 *
 *  This class contains the code for preparing and rendering
 *  3D scenes, including the shader settings.
 ***********************************************************/
class SceneManager
{
public:
	// constructor
	SceneManager(ShaderManager *pShaderManager);
	// destructor
	~SceneManager();

	struct TEXTURE_INFO
	{
		std::string tag;
		uint32_t ID;
	};

	struct OBJECT_MATERIAL
	{
		float ambientStrength;
		glm::vec3 ambientColor;
		glm::vec3 diffuseColor;
		glm::vec3 specularColor;
		float shininess;
		std::string tag;
	};

private:
	// pointer to shader manager object
	ShaderManager* m_pShaderManager;
	// pointer to basic shapes object
	ShapeMeshes* m_basicMeshes;
	// total number of loaded textures
	int m_loadedTextures;
	// loaded textures info
	TEXTURE_INFO m_textureIDs[16];
	// defined object materials
	std::vector<OBJECT_MATERIAL> m_objectMaterials;

	// load texture images and convert to OpenGL texture data
	bool CreateGLTexture(const char* filename, std::string tag);
	// bind loaded OpenGL textures to slots in memory
	void BindGLTextures();
	// free the loaded OpenGL textures
	void DestroyGLTextures();
	// find a loaded texture by tag
	int FindTextureID(std::string tag);
	int FindTextureSlot(std::string tag);
	// find a defined material by tag
	bool FindMaterial(std::string tag, OBJECT_MATERIAL& material);

	// set the transformation values 
	// into the transform buffer
	void SetTransformations(
		glm::vec3 scaleXYZ,
		float XrotationDegrees,
		float YrotationDegrees,
		float ZrotationDegrees,
		glm::vec3 positionXYZ);

	// set the color values into the shader
	void SetShaderColor(
		float redColorValue,
		float greenColorValue,
		float blueColorValue,
		float alphaValue);

	// set the texture data into the shader
	void SetShaderTexture(
		std::string textureTag);

	// set the UV scale for the texture mapping
	void SetTextureUVScale(
		float u, float v);

	// set the object material into the shader
	void SetShaderMaterial(
		std::string materialTag);

	// Define the surface materials used in the scene
	void DefineObjectMaterials();

	// Configure the light sources for the scene
	void SetupSceneLights();

	// Identify the primitive mesh used to draw an object
	enum class MeshType
	{
		Plane,
		Box,
		Sphere,
		Cylinder,
		Cone,
		Torus
	};

	// Draw a primitive mesh based on its shape type.
	void DrawMesh(MeshType mesh);

	// Draw a textured shape with its transformations,
	// texture coordinates, and surface material
	void DrawTexturedMesh(
		MeshType mesh,
		glm::vec3 scale,
		glm::vec3 rotation,
		glm::vec3 position,
		const std::string& textureTag,
		glm::vec2 uvScale,
		const std::string& materialTag
	);

	// Draw a solid-colored shape with its transformations
	// and surface material.
	void DrawColoredMesh(
		MeshType mesh,
		glm::vec3 scale,
		glm::vec3 rotation,
		glm::vec3 position,
		glm::vec4 color,
		const std::string& materialTag
	);

	// Render the individual items in the scene
	void DrawShelf();

	// Render the character's body and belly
	void DrawBody(
		glm::vec3 offset,
		const std::string& primaryTexture,
		const std::string& accentTexture);

	// Render the character's head and facial features
	void DrawHead(
		glm::vec3 offset,
		const std::string& primaryTexture,
		const std::string& accentTexture,
		glm::vec4 noseColor);

	// Render the character's arms, paws, legs, and feet
	void DrawLimbs(
		glm::vec3 offset,
		const std::string& primaryTexture,
		const std::string& accentTexture);

	// Render the complete Bingo character
	void DrawBingo(glm::vec3 offset);

	// Render the complete Bluey character
	void DrawBluey(glm::vec3 offset);

	// Render the stuffed lamb
	void DrawLamb(glm::vec3 offset);

	// Render the fishing pole and hanging fish
	void DrawFishingPole(glm::vec3 offset);

public:

	// The following methods are for the students to 
	// customize for their own 3D scene
	void PrepareScene();
	void RenderScene();

};