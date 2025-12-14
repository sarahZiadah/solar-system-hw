#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include "tools/Polygon.h"
#include "tools/Cube.h"
#include <learnopengl/shader_m.h>
#include <learnopengl/camera.h>
#include <learnopengl/model.h>
#include "stb_image.h"

using namespace std;
using namespace glm;

int SCR_WIDTH = 1280;
int SCR_HEIGHT = 720;

Camera camera(vec3(0.0f, 0.0f, 4.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

float deltaTime = 0.0f;
float lastFrame = 0.0f;
float simTime = 0.0f;
float timeScale = 1.0f;
bool isPaused = false;

vec3 lightPos(0.0f, -2.5f, 0.0f);

float a = 9.0f;
float b = 5.0f;

bool accelerateForSolar = false;
bool accelerateForLunar = false;

bool g_was_pressed = false;
bool h_was_pressed = false;
bool j_was_pressed = false;

int checkEclipse(const glm::vec3& sunPos, const glm::vec3& earthPos, const glm::vec3& moonPos);
void accelerateForSolarEclipse();
void accelerateForLunarEclipse();
void resumeNormalMotion();
void processInput(GLFWwindow* window);
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn);
void framebuffer_size_callback(GLFWwindow* window, int width, int height);

vector<GLuint> loadTextures(vector<string> paths, GLuint wrapOption = GL_REPEAT, GLuint filterOption = GL_LINEAR) {
	vector<GLuint> textures = {};

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapOption);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapOption);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filterOption);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filterOption);

	for (string path : paths)
	{
		unsigned int texture;
		glGenTextures(1, &texture);
		glBindTexture(GL_TEXTURE_2D, texture);
		int width, height, nrChannels;
		unsigned char* data = stbi_load(path.c_str(), &width, &height, &nrChannels, 0);


		if (data)
		{
			GLenum format = (nrChannels == 1 ? GL_RED : GL_RGB);
			glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
			glGenerateMipmap(GL_TEXTURE_2D);
		}
		else
			std::cout << "Failed to load texture" << std::endl;
		stbi_image_free(data);

		textures.push_back(texture);
	}

	return textures;
}

int main()
{
	glfwInit();
	GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Solar System", NULL, NULL);
	glfwMakeContextCurrent(window);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
	glfwSetCursorPosCallback(window, mouse_callback);
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

	gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);

	Shader allShader("./shaders/vs/L5.vs", "./shaders/fs/L5-Model.fs");
	Shader lightSourceShader("./shaders/vs/LightSource.vs", "./shaders/fs/LightSource.fs");

	glEnable(GL_DEPTH_TEST);

	stbi_set_flip_vertically_on_load(true);

	vector<string> texturePaths = {};
	texturePaths.push_back("./textures/earthmap1k.jpg");
	texturePaths.push_back("./textures/moonmap2k.jpg");
	texturePaths.push_back("./textures/sunmap.jpg");
	vector<GLuint> textures = loadTextures(texturePaths);

	Model earth("./models/ball.glb");
	Model moon("./models/ball.glb");
	Model sun("./models/ball.glb");

	while (!glfwWindowShouldClose(window))
	{
		allShader.use();

		float currentFrame = static_cast<float>(glfwGetTime());
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;
		float time = simTime;

		processInput(window);

		if (!isPaused) simTime += deltaTime * timeScale;

		glClearColor(0.12f, 0.12f, 0.12f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		mat4 projection = mat4(1.0f);
		projection = perspective(radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
		allShader.setMat4("projection", projection);

		mat4 view = mat4(1.0f);
		view = view = camera.GetViewMatrix();
		allShader.setMat4("view", view);

		mat4 trans = mat4(1.0f);
		trans = rotate(trans, time, vec3(1.0f, 0.0f, 1.0f));


		allShader.setVec3("lightPos", lightPos);
		allShader.setVec3("viewPos", camera.Position);
		allShader.setVec3("objectColor", vec3(1.0f, 1.0f, 1.0f));

		allShader.setVec3("lightPosSun", vec3(0.0f, 0.0f, 0.0f));
		allShader.setVec3("lightPosMoon", vec3(9.0f, 0.0f, 0.0f));


		mat4 sunModel = mat4(1.0f);
		sunModel = scale(sunModel, vec3(1.5f));
		allShader.setMat4("model", sunModel);

		allShader.setBool("isSun", true);
		glBindTexture(GL_TEXTURE_2D, textures[2]);
		sun.Draw(allShader);

		mat4 earthModel = mat4(1.0f);

		float angle = time * 0.3f;

		float x = a * cos(angle);
		float z = b * sin(angle);

		glm::vec3 sunPos(0.0f, 0.0f, 0.0f);
		glm::vec3 earthPos(x, 0.0f, z); 
		glm::vec3 moonPos = earthPos + glm::vec3(
			2.0f * cos(time * 2.0f),
			0.0f,
			2.0f * sin(time * 2.0f)
		);

		if (!isPaused && (accelerateForSolar || accelerateForLunar))
		{
			int ev = checkEclipse(sunPos, earthPos, moonPos);

			if (ev == 1 && accelerateForSolar)
			{
				cout << "Solar eclipse found.\n";
				isPaused = true;
				timeScale = 0;
				accelerateForSolar = false;
			}

			if (ev == -1 && accelerateForLunar)
			{
				cout << "Lunar eclipse found.\n";
				isPaused = true;
				timeScale = 0;
				accelerateForLunar = false;
			}
		}


		earthModel = translate(earthModel, vec3(x, 0.0f, z));
		earthModel = rotate(earthModel, time * 0.5f, vec3(0.0f, 1.0f, 0.0f));
		earthModel = rotate(earthModel, time * 1.0f, vec3(0.0f, 1.0f, 0.0f));
		earthModel = scale(earthModel, vec3(1.0f));
		allShader.setMat4("model", earthModel);

		allShader.setBool("isSun", false);
		allShader.setBool("isMoon", false);
		glBindTexture(GL_TEXTURE_2D, textures[0]);
		earth.Draw(allShader);

		mat4 moonModel = translate(mat4(1.0f), moonPos);
		moonModel = scale(moonModel, vec3(0.5f));
		allShader.setMat4("model", moonModel);

		allShader.setBool("isSun", false);
		allShader.setBool("isMoon", true);
		glBindTexture(GL_TEXTURE_2D, textures[1]);
		moon.Draw(allShader);

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glfwTerminate();
	return 0;
}

void processInput(GLFWwindow* window)
{
	if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		glfwSetWindowShouldClose(window, true);
	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		camera.ProcessKeyboard(FORWARD, deltaTime);
	if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
		camera.ProcessKeyboard(BACKWARD, deltaTime);
	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
		camera.ProcessKeyboard(LEFT, deltaTime);
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
		camera.ProcessKeyboard(RIGHT, deltaTime);

	int g = glfwGetKey(window, GLFW_KEY_G);
	if (g == GLFW_PRESS && !g_was_pressed)
		accelerateForSolarEclipse();
	g_was_pressed = (g == GLFW_PRESS);

	int h = glfwGetKey(window, GLFW_KEY_H);
	if (h == GLFW_PRESS && !h_was_pressed)
		accelerateForLunarEclipse();
	h_was_pressed = (h == GLFW_PRESS);

	int j = glfwGetKey(window, GLFW_KEY_J);
	if (j == GLFW_PRESS && !j_was_pressed)
		resumeNormalMotion();
	j_was_pressed = (j == GLFW_PRESS);
}


void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
	float xpos = static_cast<float>(xposIn);
	float ypos = static_cast<float>(yposIn);

	if (firstMouse)
	{
		lastX = xpos;
		lastY = ypos;
		firstMouse = false;
	}

	float xoffset = xpos - lastX;
	float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top

	lastX = xpos;
	lastY = ypos;

	camera.ProcessMouseMovement(xoffset, yoffset);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	glViewport(0, 0, width, height);
}

int checkEclipse(const vec3& sunPos, const vec3& earthPos, const glm::vec3& moonPos)
{
	vec3 se = earthPos - sunPos;
	vec3 sm = moonPos - sunPos;

	float dse = length(se);
	float dsm = length(sm);

	if (dse == 0 || dsm == 0) return 0;

	float crossMag = length(cross(normalize(se), normalize(sm)));
	const float EPS = 0.02f;


	if (crossMag > EPS) return 0;

	if (dsm < dse)  return 1;   // Solar eclipse
	if (dse < dsm)  return -1;  // Lunar eclipse

	return 0;
}

void accelerateForSolarEclipse() {
	accelerateForSolar = true;
	accelerateForLunar = false;
	timeScale = 6.0f;
	isPaused = false;
	cout << "Searching for solar eclipse...\n";
}

void accelerateForLunarEclipse() {
	accelerateForLunar = true;
	accelerateForSolar = false;
	timeScale = 6.0f;
	isPaused = false;
	cout << "Searching for lunar eclipse...\n";
}

void resumeNormalMotion() {
	accelerateForSolar = false;
	accelerateForLunar = false;
	timeScale = 1.0f;
	isPaused = false;
	cout << "Simulation resumed.\n";
}
