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
extern const int WIDTH = 1024;
extern const int HEIGHT = 768;

DrawingWindow window = DrawingWindow(WIDTH, HEIGHT);
RedNoiseRenderer redNoise = RedNoiseRenderer();
BlueNoiseRenderer blueNoise = BlueNoiseRenderer();
ColourSpectrumRenderer colourSpectrum = ColourSpectrumRenderer();
RasterisedRenderer rasterised = RasterisedRenderer();
RayTracedRenderer raytraced = RayTracedRenderer();
WireframeRenderer wireframe = WireframeRenderer();

Renderer* currentRenderer = &raytraced;
bool savingFrames = true;
int frameCounter = 0;
bool lookAtSphere = false;

glm::vec3 cameraPosition{0.0,0.0,4.0};
glm::mat3 cameraOrientation{1, 0, 0, 0, 1, 0, 0, 0, 1};
bool orbiting = false;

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

constexpr float identDuration = 23.0f;

void updateIdentCamera(float time) {
    const float t = std::fmod(time, identDuration);

    const glm::vec3 boxTarget(0.0f, 0.0f, 0.0f);
    const glm::vec3 boxWide(0.0f, 0.8f, 5.5f);
    const glm::vec3 boxClose(0.0f, 0.8f, 3.8f);

    const glm::vec3 sphereTarget(-3.8f, -0.8f, 2.5f);
    const glm::vec3 sphereWide(-1.5f, 0.2f, 6.0f);
    const glm::vec3 sphereClose = glm::mix(sphereWide, sphereTarget, 0.25f);

    // Set the effects before draw() so they match the shot being rendered.
    raytraced.setShadingMode(t < 3.0f || t >= 22.5f ? 4 : 5);
    raytraced.softShadows = t < 12.0f || t >= 22.5f;
    raytraced.depthOfField = t >= 15.0f && t < 20.0f;

    if (t < 3.0f) {
        cameraPosition = glm::mix(boxWide, boxClose, smooth01(t / 3.0f));
        lookAt(boxTarget);
    } else if (t < 6.0f) {
        cameraPosition = glm::mix(boxClose, boxWide, smooth01((t - 3.0f) / 3.0f));
        lookAt(boxTarget);
    } else if (t < 12.0f) {
        const float angle = 6.2831853f * smooth01((t - 6.0f) / 6.0f);
        cameraPosition = boxTarget + glm::vec3(
            5.5f * std::sin(angle), 0.8f, 5.5f * std::cos(angle)
        );
        lookAt(boxTarget);
    } else if (t < 15.0f) {
        const float u = smooth01((t - 12.0f) / 3.0f);
        cameraPosition = glm::mix(boxWide, sphereWide, u);
        lookAt(glm::mix(boxTarget, sphereTarget, u));
    } else if (t < 16.0f) {
        cameraPosition = sphereWide;
        lookAt(sphereTarget);
    } else if (t < 18.0f) {
        cameraPosition = glm::mix(sphereWide, sphereClose,
                                  smooth01((t - 16.0f) / 2.0f));
        lookAt(sphereTarget);
    } else if (t < 20.0f) {
        cameraPosition = glm::mix(sphereClose, sphereWide,
                                  smooth01((t - 18.0f) / 2.0f));
        lookAt(sphereTarget);
    } else {
        const float u = smooth01((t - 20.0f) / 3.0f);
        cameraPosition = glm::mix(sphereWide, boxWide, u);
        lookAt(glm::mix(sphereTarget, boxTarget, u));
    }
}

void orbitTurn() {
	if (orbiting){
		float angle = 0.01;
		glm::vec3 middle(0.0,0.0,0.0);

		glm::mat3 orbit(std::cos(angle), 0,  -std::sin(angle), 0, 1, 0, std::sin(angle),0, std::cos(angle));
		glm::vec3 cameraDistance = cameraPosition - middle;
		cameraPosition = middle + (orbit * cameraDistance);
		lookAt(middle);
	}}

// Core 3D rendering data structures (for when we eventually get around to working in 3D ;o)
std::vector<ModelTriangle> triangles;
std::vector<Colour> palette;
glm::vec3 lightPosition(0.45, 0.65, 0.6);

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
	if (event.type == SDL_KEYDOWN) {
		if (event.key.keysym.sym == SDLK_LEFT) rotateCameraY(-turn);
		else if (event.key.keysym.sym == SDLK_RIGHT) rotateCameraY(turn);
		else if (event.key.keysym.sym == SDLK_UP) rotateCameraX(-turn);
		else if (event.key.keysym.sym == SDLK_DOWN) rotateCameraX(turn);
		else if (event.key.keysym.sym == SDLK_u)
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
		else if (event.key.keysym.sym == SDLK_w) cameraPosition.z -= 0.1;
		else if (event.key.keysym.sym == SDLK_s) cameraPosition.z += 0.1;
		else if (event.key.keysym.sym == SDLK_a) cameraPosition.x -= 0.1;
		else if (event.key.keysym.sym == SDLK_d) cameraPosition.x += 0.1;
		else if (event.key.keysym.sym == SDLK_q) cameraPosition.y -= 0.1;
		else if (event.key.keysym.sym == SDLK_e) cameraPosition.y += 0.1;

		else if (event.key.keysym.sym == SDLK_k) rotateOrientationX(-turn);
		else if (event.key.keysym.sym == SDLK_i) rotateOrientationX(turn);
		else if (event.key.keysym.sym == SDLK_l) rotateOrientationY(-turn);
		else if (event.key.keysym.sym == SDLK_j) rotateOrientationY(turn);

		else if (event.key.keysym.sym == SDLK_o) {orbiting = !orbiting;}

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

		else if (event.key.keysym.sym == SDLK_7) lightPosition.x -= 0.3;
		else if (event.key.keysym.sym == SDLK_8) lightPosition.x += 0.3;
		else if (event.key.keysym.sym == SDLK_9) lightPosition.y -= 0.3;
		else if (event.key.keysym.sym == SDLK_0) lightPosition.y += 0.3;
		else if (event.key.keysym.sym == SDLK_6) lightPosition.z -= 0.3;
		else if (event.key.keysym.sym == SDLK_p) lightPosition.z += 0.3;

		else if (event.key.keysym.sym == SDLK_h) {raytraced.softShadows = !raytraced.softShadows;}
		else if (event.key.keysym.sym == SDLK_b) {
			raytraced.depthOfField = !raytraced.depthOfField;
			std::cout << "depth of field on"<<std::endl;
		}
		else if (event.key.keysym.sym == SDLK_n) {raytraced.apertureMask = (raytraced.apertureMask +1)% 2;}

		else if (event.key.keysym.sym == SDLK_t) {
			lookAtSphere = !lookAtSphere;
			if (lookAtSphere){
				lookAt(glm::vec3(-4.0, -0.8, 3.0));
			} else{
				lookAt(glm::vec3(0.0));
			}
			std::cout << "next scene"<<std::endl;
		};
	}
}

int main(int argc, char *argv[]) {
	bool cameraPathEnabled = true;
	SDL_Event event;
	const Uint32 previewStart = SDL_GetTicks();
	while (true) {
		// We MUST poll for events - otherwise the window will freeze !
		if (window.pollForInputEvents(event)) handleEvent(event, window);
		// if (cameraPathEnabled) {
		const float previewTime = (SDL_GetTicks() - previewStart)/1000.0f;
		updateIdentCamera(savingFrames ? frameCounter / 30.0f : previewTime);
			// updateIdentCamera(animationTime);
		// } else {
		// 	orbitTurn();
		// }
		// In C++ we can't use "." notation for dynamic dispatch, so we have to use -> instead :o(
		currentRenderer->draw(window);
		// Need to ask the SDL window to render the frame, otherwise nothing actually gets shown on the screen !
		window.renderFrame();
		if (frameCounter >= 690) { // 23 seconds × 30 fps
			savingFrames = false;
		}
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
// mkdir -p "$HOME/.local/bin"
// cd "$(mktemp -d)"
// wget https://johnvansickle.com/ffmpeg/releases/ffmpeg-release-amd64-static.tar.xz
// tar -xf ffmpeg-release-amd64-static.tar.xz
// install -m 755 ffmpeg-*-amd64-static/ffmpeg "$HOME/.local/bin/ffmpeg"
// "$HOME/.local/bin/ffmpeg" -version

// "$HOME/.local/bin/ffmpeg" -framerate 30 -i "saved-frames/%06d.ppm" -vf "scale=640:480" -c:v libx264 -crf 20 -pix_fmt yuv420p ident.mp4