#if defined (__APPLE__)
    #define GLFW_INCLUDE_GLCOREARB
    #define GL_SILENCE_DEPRECATION
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp> //core glm functionality
#include <glm/gtc/matrix_transform.hpp> //glm extension for generating common transformation matrices
#include <glm/gtc/matrix_inverse.hpp> //glm extension for computing inverse matrices
#include <glm/gtc/type_ptr.hpp> //glm extension for accessing the internal data structure of glm types

#include "Window.h"
#include "Shader.hpp"
#include "Camera.hpp"
#include "Model3D.hpp"
#include "SkyBox.hpp"
#include <fstream>
#include <string>
#include <cstdio>
#include <iostream>
#include <vector>
#include <algorithm>
#include <stdexcept>

//fog
const glm::vec3 FOG_COLOR(0.45f, 0.45f, 0.45f);
const float CAMERA_FAR_PLANE = 1000.0f;

// window
gps::Window myWindow;

//tile
gps::Model3D leafTile, pathTile;
const float TILE_SIZE = 150.0f;
const int ROW_RADIUS = 6;
const int COL_RADIUS = 2;
float TREE_SCALE = 20.0f;

//wire frame
bool wireframe = false;
bool vertexMode = false;
bool daytime = true;
bool lampLightsEnabled = true;

//character
double deltaTime = 0.0;
double lastFrame = 0.0;
double walkTime = 0.0;
const float CHAR_SCALE = 20.0f;
gps::Model3D character;
const int WALK_FRAMES = 16;
glm::vec3 walkOffset[WALK_FRAMES];
gps::Model3D walk_animation[WALK_FRAMES];
const float MODEL_YAW_OFFSET = 0.0f;
const float CHAR_DISTANCE = 100.0f;
const float TURN_SPEED = 10.0f;

// trees
const std::string tree_obj_locations[] = {
	"models/trees/autumn-beech-obj/autumn-beech.obj",
	"models/trees/autumn-cherry-tree-obj/autumn-cherry-tree.obj",
	"models/trees/autumn-horse-chestnut-obj/autumn-horse-chestnut.obj",
	"models/trees/autumn-lime-tree-obj/autumn-lime-tree.obj",
	"models/trees/autumn-oak-obj/autumn-oak.obj",
	"models/trees/ginkgo-tree-in-autumn-obj/ginkgo-tree-in-autumn.obj",
	"models/trees/half-bare-autumn-tree-obj/half-bare-autumn-tree.obj",
	"models/trees/japanese-maple-in-autumn-obj/japanese-maple-in-autumn.obj",
	"models/trees/scarlet-oak-obj/scarlet-oak.obj",
	"models/trees/sweetgum-in-autumn-obj/sweetgum-in-autumn.obj"
};

const unsigned long tree_type_count = std::size(tree_obj_locations);
gps::Model3D forest[tree_type_count];
float TREE_ANGLE = 0.0f;

//lamps
const std::string lamp_obj_location = "models/victorian-gas-lamp-obj/victorian-gas-lamp.obj";
gps::Model3D lamp;
const float LAMP_SCALE = 20.0f;
const float LAMP_BULB_HEIGHT = 3.05f;
const float LAMP_SIDE_OFFSET = 75.0f;
const float LAMP_YAW_OFFSET = 0.0f;
std::vector<glm::vec3> lampLights;

// matrices
glm::mat4 model;
glm::mat4 view;
glm::mat4 projection;
glm::mat3 normalMatrix;

// light parameters
glm::vec3 lightDir;
glm::vec3 lightColor;

// shader uniform locations
GLint modelLoc;
GLint viewLoc;
GLint projectionLoc;
GLint normalMatrixLoc;
GLint lightDirLoc;
GLint lightColorLoc;

// camera
gps::Camera myCamera(
	glm::vec3(80.0f, 60.0f, 650.0f),
	glm::vec3(80.0f, 40.0f, 550.0f),
	glm::vec3(0.0f, 1.0f, 0.0f)
);
GLfloat cameraSpeed = 5.0f;
const float MOVE_SPEED = 150.0f;
GLboolean pressedKeys[1024];
GLfloat angle;

GLuint CubeMapID;
gps::SkyBox mySkyBox;

// shaders
gps::Shader myBasicShader;
gps::Shader skyboxShader;
gps::Shader shadowShader;

const GLuint SHADOW_MAP_SIZE = 2048;
const GLuint SHADOW_TEXTURE_UNIT = 7;
GLuint shadowFramebuffer;
GLuint shadowDepthTexture;
glm::mat4 lightSpaceTrMatrix;

GLenum glCheckError_(const char *file, int line)
{
	GLenum errorCode;
	while ((errorCode = glGetError()) != GL_NO_ERROR) {
		std::string error;
		switch (errorCode) {
            case GL_INVALID_ENUM:
                error = "INVALID_ENUM";
                break;
            case GL_INVALID_VALUE:
                error = "INVALID_VALUE";
                break;
            case GL_INVALID_OPERATION:
                error = "INVALID_OPERATION";
                break;
            case GL_OUT_OF_MEMORY:
                error = "OUT_OF_MEMORY";
                break;
            case GL_INVALID_FRAMEBUFFER_OPERATION:
                error = "INVALID_FRAMEBUFFER_OPERATION";
                break;
        }
		std::cout << error << " | " << file << " (" << line << ")" << std::endl;
	}
	return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

void windowResizeCallback(GLFWwindow* window, int width, int height) {
	fprintf(stdout, "Window resized! New width: %d , and height: %d\n", width, height);

	int fbWidth, fbHeight;
	glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
	if (fbWidth == 0 || fbHeight == 0) return;

	myWindow.setWindowDimensions({fbWidth, fbHeight});
	glViewport(0, 0, fbWidth, fbHeight);

	projection = glm::perspective(glm::radians(45.0f),
								  (float)fbWidth / (float)fbHeight,
								  0.1f, CAMERA_FAR_PLANE);
	myBasicShader.useShaderProgram();
	glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }

	if (key == GLFW_KEY_1 && action == GLFW_PRESS) {
		wireframe = !wireframe;
		vertexMode = false;
	}

	if (key == GLFW_KEY_2 && action == GLFW_PRESS) {
		vertexMode = !vertexMode;
		wireframe = false;
	}
	glPolygonMode(GL_FRONT_AND_BACK, vertexMode ? GL_POINT : (wireframe ? GL_LINE : GL_FILL));

	if (key == GLFW_KEY_3 && action == GLFW_PRESS) {
		glm::mat4 rotMat = glm::rotate(glm::mat4(1.0f), glm::radians(15.0f), glm::vec3(1.0f, 0.0f, 0.0f));
		lightDir = glm::normalize(glm::vec3(rotMat * glm::vec4(lightDir, 0.0f)));

		glm::vec3 zAxis(0.0f, 0.0f, 1.0f);
		if (glm::abs(glm::dot(lightDir, zAxis)) > 0.999f) {
			daytime = !daytime;
		}
	}
	if (key == GLFW_KEY_4 && action == GLFW_PRESS) {
		lampLightsEnabled = !lampLightsEnabled;
	}

	if (key == GLFW_KEY_5 && action == GLFW_PRESS) {
		TREE_ANGLE += 15.0f;
	}

	if (wireframe || vertexMode) glDisable(GL_CULL_FACE); else glEnable(GL_CULL_FACE);

	if (key >= 0 && key < 1024) {
        if (action == GLFW_PRESS) {
            pressedKeys[key] = true;
        } else if (action == GLFW_RELEASE) {
            pressedKeys[key] = false;
        }
    }
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
	static bool firstMouse = true;
	static double lastX = 0.0, lastY = 0.0;
	const float sensitivity = 0.1f;

	if (firstMouse) {
		lastX = xpos;
		lastY = ypos;
		firstMouse = false;
		return;
	}

	float yaw   = (float)(xpos - lastX) * sensitivity;
	float pitch = (float)(lastY - ypos) * sensitivity;
	lastX = xpos;
	lastY = ypos;

	myCamera.rotate(pitch, yaw);

	view = myCamera.getViewMatrix();
	myBasicShader.useShaderProgram();
	glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
	normalMatrix = glm::mat3(glm::inverseTranspose(view * model));

}

void processMovement() {
	float step = MOVE_SPEED * (float)deltaTime;
	bool moved = false;

	if (pressedKeys[GLFW_KEY_W]) {
		myCamera.move(gps::MOVE_FORWARD, step); moved = true;
	}
	if (pressedKeys[GLFW_KEY_S]) {
		myCamera.move(gps::MOVE_BACKWARD, step); moved = true;
	}
	if (pressedKeys[GLFW_KEY_A]) {
		myCamera.move(gps::MOVE_LEFT, step); moved = true;
	}
	if (pressedKeys[GLFW_KEY_D]) {
		myCamera.move(gps::MOVE_RIGHT, step); moved = true;
	}


	if (moved) {
		view = myCamera.getViewMatrix();
		myBasicShader.useShaderProgram();
		glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
		normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
	}
}

void initOpenGLWindow() {
    myWindow.Create(1024, 768, "OpenGL Project Core");
}

void setWindowCallbacks() {
	glfwSetWindowSizeCallback(myWindow.getWindow(), windowResizeCallback);
    glfwSetKeyCallback(myWindow.getWindow(), keyboardCallback);
    glfwSetCursorPosCallback(myWindow.getWindow(), mouseCallback);
}

void initOpenGLState() {
	glClearColor(0.7f, 0.7f, 0.7f, 1.0f);
	glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);
    glEnable(GL_FRAMEBUFFER_SRGB);
	glEnable(GL_DEPTH_TEST); // enable depth-testing
	glDepthFunc(GL_LESS); // depth-testing interprets a smaller value as "closer"
	glEnable(GL_CULL_FACE); // cull face
	glCullFace(GL_BACK); // cull back face
	glFrontFace(GL_CCW); // GL_CCW for counter clock-wise
}

void loadTileModels() {
	leafTile.LoadModel("models/tiles/tile_leaves.obj");
	pathTile.LoadModel("models/tiles/tile_path.obj");
}

void loadDecoratingModels() {
	for (int i =0 ; i< tree_type_count; i++) {
		forest[i].LoadModel(tree_obj_locations[i]);
	}
	lamp.LoadModel(lamp_obj_location);
}

glm::vec3 translateWalkModelToStartLocation(const char* path) {
	std::ifstream f(path);
	std::string line;
	std::vector<glm::vec3> verts;
	while (std::getline(f, line)) {
		if (line.size() > 2 && line[0] == 'v' && line[1] == ' ') {
			float x, y, z;
			if (sscanf(line.c_str() + 2, "%f %f %f", &x, &y, &z) == 3) {
				verts.push_back(glm::vec3(x, y, z));
			}
		}
	}
	if (verts.empty()) return glm::vec3(0.0f);

	float minY = verts[0].y, maxY = verts[0].y;
	for (const auto& v : verts) {
		minY = std::min(minY, v.y);
		maxY = std::max(maxY, v.y);
	}
	float lo = minY + 0.45f * (maxY - minY);
	float hi = minY + 0.55f * (maxY - minY);

	glm::dvec3 sum(0.0);
	size_t n = 0;
	for (const auto& v : verts) {
		if (v.y >= lo && v.y <= hi) {
			sum += glm::dvec3(v.x, 0.0, v.z);
			n++;
		}
	}
	return n ? glm::vec3(sum / (double)n) : glm::vec3(0.0f);
}

void loadCharacterModels() {
	character.LoadModel("models/character/idle.obj");
	glm::vec3 refRoot(0.0f);
	for (int k = 0; k < WALK_FRAMES; k++) {
		int i = 2 * k + 1;
		char path[64];
		snprintf(path, sizeof(path), "models/character/walk_%03d.obj", i);
		walk_animation[k].LoadModel(path);
		glm::vec3 root = translateWalkModelToStartLocation(path);
		if (k == 0) refRoot = root;
		walkOffset[k] = refRoot - root;
	}
}

void initModels() {
	glfwHideWindow(myWindow.getWindow());
	loadTileModels();
	loadDecoratingModels();
	loadCharacterModels();
	glfwShowWindow(myWindow.getWindow());
}


void renderTrees(gps::Shader shader, int row, int col,GLint shaderModelLoc, GLint shaderNormalMatrixLoc) {
	for (float tree_row = row - 0.5f; tree_row <= row + 0.5f; tree_row += 0.5f) {
		for (float tree_col = col - 0.5f; tree_col <= col + 0.5f; tree_col += 0.5f) {

			unsigned h = (unsigned)(tree_row * 100.0f * 73856093) ^ (unsigned)(tree_col * 100.0f * 19349663);
			if ((h % 100) < 30) continue;
			int treeType = h % tree_type_count;

			float jitterX = ((h % 200) / 1000.0f) - 0.1f;
			float jitterZ = (((h / 200) % 200) / 1000.0f) - 0.1f;
			if (col == -1) {
				jitterX -= 0.2f;
			}
			else if (col == 1) {
				jitterX += 0.2f;
			}
			glm::mat4 treeModel = glm::translate(glm::mat4(1.0f),
				glm::vec3((tree_col + jitterX + 0.5f) * TILE_SIZE, 0.0f, (tree_row + jitterZ + 0.5f) * TILE_SIZE));
			treeModel = glm::rotate(treeModel, glm::radians((float)(h % 360) + TREE_ANGLE), glm::vec3(0.0f, 1.0f, 0.0f));

			treeModel = glm::scale(treeModel, glm::vec3(TREE_SCALE));
			glm::mat3 treeNormal = glm::mat3(glm::inverseTranspose(view * treeModel));

			glUniformMatrix4fv(shaderModelLoc, 1, GL_FALSE, glm::value_ptr(treeModel));
			glUniformMatrix3fv(shaderNormalMatrixLoc, 1, GL_FALSE, glm::value_ptr(treeNormal));
			forest[treeType].Draw(shader);
		}
	}
}

void renderLamp(gps::Shader shader, int row, int col, GLint shaderModelLoc, GLint shaderNormalMatrixLoc) {
	int m = ((row % 4) + 4) % 4;
	if (m != 1 && m != 2) return;

	bool is_on_left = row % 2 == 0;
	float side = is_on_left ? -1.0f : 1.0f;

	glm::vec3 lampPos(
		(col + 0.5f) * TILE_SIZE + side * LAMP_SIDE_OFFSET,
		0.0f,
		(row + 0.5f) * TILE_SIZE);

	glm::mat4 lampModel = glm::translate(glm::mat4(1.0f), lampPos);
	lampModel = glm::rotate(lampModel, glm::radians(-side * 90.0f + LAMP_YAW_OFFSET), glm::vec3(0.0f, 1.0f, 0.0f));
	lampModel = glm::scale(lampModel, glm::vec3(LAMP_SCALE));
	glm::mat3 lampNormal = glm::mat3(glm::inverseTranspose(view * lampModel));

	glUniformMatrix4fv(shaderModelLoc, 1, GL_FALSE, glm::value_ptr(lampModel));
	glUniformMatrix3fv(shaderNormalMatrixLoc, 1, GL_FALSE, glm::value_ptr(lampNormal));
	lamp.Draw(shader);
}

void renderTiles(gps::Shader shader) {
	shader.useShaderProgram();
	GLint shaderModelLoc = glGetUniformLocation(shader.shaderProgram, "model");
	GLint shaderNormalMatrixLoc = glGetUniformLocation(shader.shaderProgram, "normalMatrix");

	glm::vec3 cam = myCamera.getPosition();
	int camCol = (int)std::floor(cam.x / TILE_SIZE);
	int camRow = (int)std::floor(cam.z / TILE_SIZE);
	const float treeBoundsPadding = TREE_SCALE * 10.0f + TILE_SIZE * 0.5f;
	const float objectBoundsHeight = TREE_SCALE * 16.0f;

	for (int row = camRow - ROW_RADIUS; row <= camRow+ ROW_RADIUS; row++) {
		for (int col = camCol - COL_RADIUS; col <= camCol + COL_RADIUS; col++) {
			if (col == 0) {
				int m = ((row % 4) + 4) % 4;
				if (m != 1 && m != 2) continue;

				bool is_on_left = row % 2 == 0;
				float side = is_on_left ? -1.0f : 1.0f;

				glm::vec3 lampPos(
					(col + 0.5f) * TILE_SIZE + side * LAMP_SIDE_OFFSET,
					0.0f,
					(row + 0.5f) * TILE_SIZE);

				lampLights.push_back(lampPos + glm::vec3(0.0f, LAMP_BULB_HEIGHT * LAMP_SCALE, 0.0f));
			}
		}
	}

	int n = lampLightsEnabled ? std::min((int)lampLights.size(), 16) : 0;
	glUniform1i(glGetUniformLocation(shader.shaderProgram, "numLamps"), n);
	if (n > 0) glUniform3fv(glGetUniformLocation(shader.shaderProgram, "lampPos"), n, glm::value_ptr(lampLights[0]));
	lampLights.clear();

	for (int row = camRow - ROW_RADIUS; row <= camRow+ ROW_RADIUS; row++) {
		for (int col = camCol - COL_RADIUS; col <= camCol + COL_RADIUS; col++) {
			const glm::vec3 boundsMin(col * TILE_SIZE - treeBoundsPadding,0.0f,row * TILE_SIZE - treeBoundsPadding);
			const glm::vec3 boundsMax((col + 1) * TILE_SIZE + treeBoundsPadding,objectBoundsHeight,(row + 1) * TILE_SIZE + treeBoundsPadding);

			glm::mat4 tileModel = glm::translate(glm::mat4(1.0f), glm::vec3(col * TILE_SIZE, 0.0f, row * TILE_SIZE));
			tileModel = glm::scale(tileModel, glm::vec3(TILE_SIZE, 1.0f, TILE_SIZE));
			glm::mat3 tileNormal = glm::mat3(glm::inverseTranspose(view * tileModel));

			glUniformMatrix4fv(shaderModelLoc, 1, GL_FALSE, glm::value_ptr(tileModel));
			glUniformMatrix3fv(shaderNormalMatrixLoc, 1, GL_FALSE, glm::value_ptr(tileNormal));

			if (col == 0) {
				pathTile.Draw(shader);
				renderLamp(shader,row,col,shaderModelLoc,shaderNormalMatrixLoc);
			} else {
				leafTile.Draw(shader);
				renderTrees(shader,row,col,shaderModelLoc,shaderNormalMatrixLoc);
			}
		}
	}
}

void renderCharacter(gps::Shader shader, bool advanceAnimation = true) {
	shader.useShaderProgram();
	GLint shaderModelLoc = glGetUniformLocation(shader.shaderProgram, "model");
	GLint shaderNormalMatrixLoc = glGetUniformLocation(shader.shaderProgram, "normalMatrix");

	glm::vec3 fwd = -glm::vec3(view[0][2], view[1][2], view[2][2]);
	fwd.y = 0.0f;
	if (glm::length(fwd) < 1e-4f) fwd = glm::vec3(0.0f, 0.0f, -1.0f);
	fwd = glm::normalize(fwd);
	glm::vec3 right(-fwd.z, 0.0f, fwd.x);

	glm::vec3 dir(0.0f);
	if (pressedKeys[GLFW_KEY_W]) dir += fwd;
	if (pressedKeys[GLFW_KEY_S]) dir -= fwd;
	if (pressedKeys[GLFW_KEY_D]) dir += right;
	if (pressedKeys[GLFW_KEY_A]) dir -= right;

	static float characterFacingAngle = 0.0f;
	static bool facingInit = false;
	if (!facingInit) {
		characterFacingAngle = atan2(fwd.x, fwd.z) + MODEL_YAW_OFFSET;
		facingInit = true;
	}
	if (glm::length(dir) > 1e-4f) {
		float target = atan2(dir.x, dir.z) + MODEL_YAW_OFFSET;
		float diff = atan2(sin(target - characterFacingAngle), cos(target - characterFacingAngle));
			characterFacingAngle += diff * std::min(1.0f, TURN_SPEED * (float)deltaTime);
	}

	glm::vec3 cam = myCamera.getPosition();
	const glm::vec3 CHAR_OFFSET(0.0f, 0.0f, -CHAR_DISTANCE);
	glm::vec3 pos = cam + CHAR_OFFSET;
	pos.y = 0.0f;

	glm::mat4 charModel = glm::translate(glm::mat4(1.0f), pos);
	charModel = glm::rotate(charModel, characterFacingAngle, glm::vec3(0.0f, 1.0f, 0.0f));
	charModel = glm::scale(charModel, glm::vec3(CHAR_SCALE));
	glm::mat3 charNormal = glm::mat3(glm::inverseTranspose(view * charModel));

	glUniformMatrix4fv(shaderModelLoc, 1, GL_FALSE, glm::value_ptr(charModel));
	glUniformMatrix3fv(shaderNormalMatrixLoc, 1, GL_FALSE, glm::value_ptr(charNormal));

	bool moving = pressedKeys[GLFW_KEY_W] || pressedKeys[GLFW_KEY_A] ||
		pressedKeys[GLFW_KEY_S] || pressedKeys[GLFW_KEY_D];
	if (moving) {
		if (advanceAnimation) walkTime += deltaTime;
		int frame = (int)(walkTime * ((int)cameraSpeed) * 5) % WALK_FRAMES;
		glm::mat4 m = glm::translate(charModel, walkOffset[frame]);
		glm::mat3 n = glm::mat3(glm::inverseTranspose(view * m));
		glUniformMatrix4fv(shaderModelLoc, 1, GL_FALSE, glm::value_ptr(m));
		glUniformMatrix3fv(shaderNormalMatrixLoc, 1, GL_FALSE, glm::value_ptr(n));
		walk_animation[frame].Draw(shader);
	} else {
		if (advanceAnimation) walkTime = 0.0;
		character.Draw(shader);
	}
}

void initShaders() {
	myBasicShader.loadShader(
        "shaders/basic.vert",
        "shaders/basic.frag");
	shadowShader.loadShader("shaders/shadow.vert", "shaders/shadow.frag");
	skyboxShader.loadShader("shaders/skyboxShader.vert", "shaders/skyboxShader.frag");
	std::vector<const GLchar*> faces;
	faces.push_back("textures/skybox/right.jpg");
	faces.push_back("textures/skybox/left.jpg");
	faces.push_back("textures/skybox/up.jpg");
	faces.push_back("textures/skybox/down.jpg");
	faces.push_back("textures/skybox/back.jpg");
	faces.push_back("textures/skybox/front.jpg");
	mySkyBox.Load(faces);
}

void initShadowMap() {
	glGenFramebuffers(1, &shadowFramebuffer);
	glGenTextures(1, &shadowDepthTexture);
	glBindTexture(GL_TEXTURE_2D, shadowDepthTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, SHADOW_MAP_SIZE, SHADOW_MAP_SIZE, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	const GLfloat borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

	glBindFramebuffer(GL_FRAMEBUFFER, shadowFramebuffer);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowDepthTexture, 0);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		throw std::runtime_error("Shadow framebuffer is incomplete");
	}
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void initUniforms() {
	myBasicShader.useShaderProgram();

    model = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));
	modelLoc = glGetUniformLocation(myBasicShader.shaderProgram, "model");

	view = myCamera.getViewMatrix();
	viewLoc = glGetUniformLocation(myBasicShader.shaderProgram, "view");
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
	normalMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "normalMatrix");

	projection = glm::perspective(glm::radians(45.0f),
                               (float)myWindow.getWindowDimensions().width / (float)myWindow.getWindowDimensions().height,
                               0.1f, CAMERA_FAR_PLANE);
	projectionLoc = glGetUniformLocation(myBasicShader.shaderProgram, "projection");
	glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

	lightDir = glm::vec3(0.0f, 1.0f, 1.0f);
	lightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightDir");
	glUniform3fv(lightDirLoc, 1, glm::value_ptr(lightDir));

	lightColor = glm::vec3(1.0f, 1.0f, 1.0f); //white light
	lightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightColor");
	glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));
}

void renderScene() {
	const glm::vec3 shadowCenter = myCamera.getPosition();
	glm::vec3 shadowDir = glm::normalize(lightDir);
	if (!daytime) shadowDir = -shadowDir;
	const glm::mat4 lightView = glm::lookAt(shadowCenter + shadowDir * 2500.0f, shadowCenter, glm::vec3(0.0f, 1.0f, 0.0f));
	const glm::mat4 lightProjection = glm::ortho(-1200.0f, 1200.0f, -2400.0f, 2400.0f, 0.1f, 5000.0f);
	lightSpaceTrMatrix = lightProjection * lightView;
	glViewport(0, 0, SHADOW_MAP_SIZE, SHADOW_MAP_SIZE);
	glBindFramebuffer(GL_FRAMEBUFFER, shadowFramebuffer);
	glClear(GL_DEPTH_BUFFER_BIT);
	shadowShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(shadowShader.shaderProgram, "lightSpaceTrMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceTrMatrix));
	renderTiles(shadowShader);
	renderCharacter(shadowShader, false);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	myBasicShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(myBasicShader.shaderProgram, "lightSpaceTrMatrix"),
					   1, GL_FALSE, glm::value_ptr(lightSpaceTrMatrix));
	glUniform1i(glGetUniformLocation(myBasicShader.shaderProgram, "shadowMap"), SHADOW_TEXTURE_UNIT);
	glActiveTexture(GL_TEXTURE0 + SHADOW_TEXTURE_UNIT);
	glBindTexture(GL_TEXTURE_2D, shadowDepthTexture);
	glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "fogDensity"), 0.002f);
	glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "fogColor"), 1, glm::value_ptr(FOG_COLOR));
	glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "lightDir"), 1, glm::value_ptr(lightDir));
	glUniform1i(glGetUniformLocation(myBasicShader.shaderProgram, "daytime"), daytime);
	renderTiles(myBasicShader);
	renderCharacter(myBasicShader);

	skyboxShader.useShaderProgram();
	glUniform3fv(glGetUniformLocation(skyboxShader.shaderProgram, "fogColor"), 1, glm::value_ptr(FOG_COLOR));
	glUniform1i(glGetUniformLocation(skyboxShader.shaderProgram, "daytime"), daytime);
	mySkyBox.Draw(skyboxShader, view, projection);
}

void cleanup() {
	glDeleteFramebuffers(1, &shadowFramebuffer);
	glDeleteTextures(1, &shadowDepthTexture);
	myWindow.Delete();
}

int main(int argc, const char * argv[]) {

    try {
        initOpenGLWindow();
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    initOpenGLState();
	initModels();
	initShaders();
	try {
		initShadowMap();
	} catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		cleanup();
		return EXIT_FAILURE;
	}
	initUniforms();
    setWindowCallbacks();
	glfwSetInputMode(myWindow.getWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	glEnable(GL_CULL_FACE);
	glCheckError();
	lastFrame = glfwGetTime();
	while (!glfwWindowShouldClose(myWindow.getWindow())) {
		double now = glfwGetTime();
		deltaTime = now - lastFrame;
		lastFrame = now;

        processMovement();
	    renderScene();

		glfwPollEvents();
		glfwSwapBuffers(myWindow.getWindow());
		glFinish();

		glCheckError();
	}

	cleanup();

    return EXIT_SUCCESS;
}
