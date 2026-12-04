#include "Renderer.h"
#include "RedNoiseRenderer.h"
#include "ColourSpectrumRenderer.h"
#include "RasterisedRenderer.h"
#include <fstream>
#include <vector>

#include "BlueNoiseRenderer.h"
#include "RayTracedRenderer.h"
#include "WireframeRenderer.h"

// Define globals for WIDTH and HEIGHT of the window (can be accessed from any renderer)
extern const int WIDTH = 640;
extern const int HEIGHT = 480;

DrawingWindow window = DrawingWindow(WIDTH, HEIGHT);
RedNoiseRenderer redNoise = RedNoiseRenderer();
BlueNoiseRenderer blueNoise = BlueNoiseRenderer();
ColourSpectrumRenderer colourSpectrum = ColourSpectrumRenderer();
RasterisedRenderer rasterised = RasterisedRenderer();
RayTracedRenderer raytraced = RayTracedRenderer();
WireframeRenderer wireframe = WireframeRenderer();

Renderer* currentRenderer = &rasterised;
bool savingFrames = false;
int frameCounter = 0;
bool lookAtSphere = false;
bool startingAnimation = true;

glm::vec3 cameraPosition{0.0,0.0,4.0};
glm::mat3 cameraOrientation{1, 0, 0, 0, 1, 0, 0, 0, 1};
bool orbiting = false;
bool lookAtActive = true;
bool cameraPathActive = false;

void lookAt(glm::vec3 target){
	glm::vec3 forward = glm::normalize(target - cameraPosition);
	glm::vec3 upright = glm::vec3(0.0, 1.0, 0.0);
	glm::vec3 right = glm::normalize(glm::cross(forward, upright));
	glm::vec3 up = glm::cross(right, forward);
	glm::vec3 back = -forward;

	cameraOrientation = glm::mat3(right, up, back); //x, y, z
}

float smooth01(float u) {
	if (u < 0.0f) u = 0.0f;
	if (u > 1.0f) u = 1.0f;
	return u * u * (3.0f - 2.0f * u);
}

void updateStartingCamera(float elapsedSeconds) { //left to right in and out
	const float phase = std::fmod(elapsedSeconds, 10.0f);
	const float u = phase < 5.0f ? smooth01(phase / 5.0f) : 1.0f - smooth01((phase - 5.0f) / 5.0f);
	const float height = glm::mix(0.55f, 0.95f, u);
	const float angle = glm::mix(-0.42f, 0.42f, u);
	const float radius = glm::mix(5.8f, 4.6f, u);

	cameraPosition = glm::vec3(radius * std::sin(angle), height, radius * std::cos(angle));

	const glm::vec3 target(glm::mix(-0.10f, 0.10f, u), -0.15f, 0.0f); //interpolates
	lookAt(target);
}

constexpr float identDuration = 10.0f;

float identSphereLift = 0.0f;//floor position

glm::vec3 lightPosition(0.45, 0.65, 0.6);


void orbitTurn() {
	if (orbiting){
		float angle = 0.01;
		glm::vec3 middle(0.0,0.0,0.0);

		glm::mat3 orbit(std::cos(angle), 0,  -std::sin(angle), 0, 1, 0, std::sin(angle),0, std::cos(angle));
		glm::vec3 cameraDistance = cameraPosition - middle;
		cameraPosition = middle + (orbit * cameraDistance);
		lookAt(middle);
	}
}

// Core 3D rendering data structures (for when we eventually get around to working in 3D ;o)
std::vector<ModelTriangle> triangles;
std::vector<Colour> palette;

//orientation rotation helpers
void rotateOrientationY(float angle){
	float c = std::cos(angle);
	float s = std::sin(angle);
	glm::mat3 rotation(c, 0, -s, 0, 1, 0, s, 0, c);
	cameraOrientation = rotation * cameraOrientation ;
}
void rotateOrientationX(float angle){
	float c = std::cos(angle);
	float s = std::sin(angle);
	glm::mat3 rotation(1, 0, 0, 0, c, s, 0, -s, c);
	cameraOrientation  = rotation * cameraOrientation ;
}

//rotation helpers
const float turn = 0.1;

void rotateCameraX(float angle){
	float c = std::cos(angle);
	float s = std::sin(angle);

	glm::mat3 rotation(1, 0, 0, 0, c, s, 0, -s, c);
	cameraPosition = rotation * cameraPosition;
}

void rotateCameraY(float angle){
	float c = std::cos(angle);
	float s = std::sin(angle);
	glm::mat3 rotation(c, 0, -s, 0, 1, 0, s, 0, c);
	cameraPosition = rotation * cameraPosition;
}


void handleEvent(SDL_Event event, DrawingWindow &window) {
	const float smallStep = 0.1;
	if (event.type == SDL_KEYDOWN) {

		if (event.key.keysym.sym == SDLK_u)
		{
			CanvasPoint p1(rand()%window.width, rand()%window.height);
			CanvasPoint p2(rand()%window.width, rand()%window.height);
			CanvasPoint p3(rand()%window.width, rand()%window.height);

			CanvasTriangle randomTriangle(p1, p2, p3);
			Colour randomColour("randomColour", rand()%256, rand()%256, rand()%256);
			rasterised.drawTriangle(window, randomTriangle,randomColour);

		}
		else if (event.key.keysym.sym == SDLK_f){
			CanvasPoint p1(rand()%window.width, rand()%window.height);
			CanvasPoint p2(rand()%window.width, rand()%window.height);
			CanvasPoint p3(rand()%window.width, rand()%window.height);
			CanvasTriangle randomTriangle(p1, p2, p3);
			Colour randomColour("randomColour", rand()%256, rand()%256, rand()%256);
			rasterised.drawFilledTriangle(window, randomTriangle,randomColour);
		}

		else if (event.key.keysym.sym == SDLK_MINUS) cameraPosition.z += smallStep;
		else if (event.key.keysym.sym == SDLK_EQUALS) cameraPosition.z -= smallStep;

		else if (event.key.keysym.sym == SDLK_UP) cameraPosition.y += smallStep;
		else if (event.key.keysym.sym == SDLK_DOWN) cameraPosition.y -= smallStep;

		else if (event.key.keysym.sym == SDLK_LEFT) cameraPosition.x -= smallStep;
		else if (event.key.keysym.sym == SDLK_RIGHT) cameraPosition.x += smallStep;

		else if (event.key.keysym.sym == SDLK_w) rotateOrientationX(turn);
		else if (event.key.keysym.sym == SDLK_a) rotateOrientationY(turn);
		else if (event.key.keysym.sym == SDLK_s) rotateOrientationX(-turn);
		else if (event.key.keysym.sym == SDLK_d) rotateOrientationY(-turn);

		else if (event.key.keysym.sym == SDLK_COMMA) rotateCameraY(-turn);
		else if (event.key.keysym.sym == SDLK_PERIOD) rotateCameraY(turn);

		else if (event.key.keysym.sym == SDLK_c) {
			cameraPathActive = !cameraPathActive;
		}
		else if (event.key.keysym.sym == SDLK_l) {
			lookAtActive = !lookAtActive;
		}
		else if (event.key.keysym.sym == SDLK_o) {orbiting = !orbiting;}

		else if (event.key.keysym.sym == SDLK_v) {
			startingAnimation = !startingAnimation;
		}

		else if (event.key.keysym.sym == SDLK_TAB) savingFrames = !savingFrames;
		else if (event.key.keysym.sym == SDLK_RETURN) window.toggleFullscreen();

		else if (event.key.keysym.sym == SDLK_1) currentRenderer = &wireframe;
		else if (event.key.keysym.sym == SDLK_2) currentRenderer = &rasterised;
		else if (event.key.keysym.sym == SDLK_3) {
			raytraced.setShadingMode(3);
			currentRenderer = &raytraced;
		}
		else if (event.key.keysym.sym == SDLK_4){
			raytraced.setShadingMode(4);
			currentRenderer = &raytraced;
		}
		else if (event.key.keysym.sym == SDLK_5){
			raytraced.setShadingMode(5);
			currentRenderer = &raytraced;
		}

		else if (event.key.keysym.sym == SDLK_m) {
			raytraced.metallicEnabled = !raytraced.metallicEnabled;
		}
		else if (event.key.keysym.sym == SDLK_e && event.key.repeat == 0) {
			raytraced.environmentMapEnabled = !raytraced.environmentMapEnabled;
		}

		else if (event.key.keysym.sym == SDLK_7) lightPosition.x -= 0.3;
		else if (event.key.keysym.sym == SDLK_8) lightPosition.x += 0.3;
		else if (event.key.keysym.sym == SDLK_9) lightPosition.y -= 0.3;
		else if (event.key.keysym.sym == SDLK_0) lightPosition.y += 0.3;
		else if (event.key.keysym.sym == SDLK_6) lightPosition.z -= 0.3;
		else if (event.key.keysym.sym == SDLK_p) lightPosition.z += 0.3;

		else if (event.key.keysym.sym == SDLK_h) {raytraced.softShadows = !raytraced.softShadows;}

		else if (event.key.keysym.sym == SDLK_r) {
			raytraced.mirrorReflections = !raytraced.mirrorReflections;
		}
		else if (event.key.keysym.sym == SDLK_g && event.key.repeat == 0) {
			raytraced.glassEnabled = !raytraced.glassEnabled;
		}
		else if (event.key.keysym.sym == SDLK_b) {
			raytraced.depthOfField = !raytraced.depthOfField;
			std::cout << "depth of field on"<<std::endl;
		}
		else if (event.key.keysym.sym == SDLK_n) {raytraced.apertureMask = (raytraced.apertureMask +1)% 2;}//change to circle mask

		else if (event.key.keysym.sym == SDLK_t && event.key.repeat == 0) {
			lookAtSphere = !lookAtSphere;
			lookAtActive = true;
		};
	}
}

int main(int argc, char *argv[]) {
	SDL_Event event;
	const Uint32 previewStart = SDL_GetTicks();
	while (true) {
		// We MUST poll for events - otherwise the window will freeze !
		if (window.pollForInputEvents(event)) handleEvent(event, window);const float previewTime = (SDL_GetTicks() - previewStart)/1000.0f;

		 if (startingAnimation) {
			updateStartingCamera(previewTime);
		} else if (orbiting) {
			orbitTurn();
		} else if (lookAtActive) {
			lookAt(lookAtSphere ? glm::vec3(-3.8f, -0.77f, 2.67f) : glm::vec3(0.0f));
		}
		// In C++ we can't use "." notation for dynamic dispatch, so we have to use -> instead :o(
		currentRenderer->draw(window);
		// Need to ask the SDL window to render the frame, otherwise nothing actually gets shown on the screen !
		window.renderFrame();

		if(savingFrames) {
			std::cout<<"Saving frames"<<std::endl;
			std::string paddedCounter = std::to_string(frameCounter);
			while(paddedCounter.length() < 6) paddedCounter = "0" + paddedCounter;
			// Use whichever image file format works best on your platform (comment out the one you don't need)
			window.savePPM("saved-frames", paddedCounter + ".ppm");
			// window.saveBMP("saved-frames", paddedCounter + ".bmp");
			frameCounter++;
		}
	}
}