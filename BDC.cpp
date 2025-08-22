#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include <string>

/**
 * Portal Birthday Card Animation
 * 
 * This application creates an animated scene featuring:
 * - A swirling portal effect with particle system
 * - A birthday card emerging from the portal
 * - Card opening animation revealing "Happy Birthday LQB" text
 * - Modern color palette: black, purple, blue
 * 
 * Dependencies: OpenGL 3.3+, GLFW, GLEW, GLM
 * 
 * Author: Senior C++/OpenGL Developer
 * Date: 2025
 */

// Constants for animation timing and visual effects
const int WINDOW_WIDTH = 1200;
const int WINDOW_HEIGHT = 800;
const float PI = 3.14159265359f;
const int MAX_PARTICLES = 500;

// Color palette
const glm::vec3 COLOR_BLACK = glm::vec3(0.05f, 0.05f, 0.1f);
const glm::vec3 COLOR_PURPLE = glm::vec3(0.4f, 0.1f, 0.6f);
const glm::vec3 COLOR_BLUE = glm::vec3(0.1f, 0.3f, 0.8f);
const glm::vec3 COLOR_LIGHT_PURPLE = glm::vec3(0.6f, 0.3f, 0.8f);
const glm::vec3 COLOR_LIGHT_BLUE = glm::vec3(0.3f, 0.6f, 1.0f);

/**
 * Particle structure for portal effect
 */
struct Particle {
    glm::vec3 position;
    glm::vec3 velocity;
    float life;
    float size;
    glm::vec3 color;
    float angle;
    float radius;
};

/**
 * Shader utility class for managing OpenGL shaders
 */
class Shader {
public:
    GLuint programID;
    
    Shader(const std::string& vertexSource, const std::string& fragmentSource) {
        GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource);
        GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
        
        programID = glCreateProgram();
        glAttachShader(programID, vertexShader);
        glAttachShader(programID, fragmentShader);
        glLinkProgram(programID);
        
        // Check linking status
        GLint success;
        glGetProgramiv(programID, GL_LINK_STATUS, &success);
        if (!success) {
            char infoLog[512];
            glGetProgramInfoLog(programID, 512, NULL, infoLog);
            std::cerr << "Shader linking failed: " << infoLog << std::endl;
        }
        
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
    }
    
    void use() { glUseProgram(programID); }
    
    void setMatrix4(const std::string& name, const glm::mat4& matrix) {
        glUniformMatrix4fv(glGetUniformLocation(programID, name.c_str()), 1, GL_FALSE, glm::value_ptr(matrix));
    }
    
    void setVec3(const std::string& name, const glm::vec3& value) {
        glUniform3fv(glGetUniformLocation(programID, name.c_str()), 1, glm::value_ptr(value));
    }
    
    void setFloat(const std::string& name, float value) {
        glUniform1f(glGetUniformLocation(programID, name.c_str()), value);
    }

private:
    GLuint compileShader(GLenum type, const std::string& source) {
        GLuint shader = glCreateShader(type);
        const char* src = source.c_str();
        glShaderSource(shader, 1, &src, NULL);
        glCompileShader(shader);
        
        GLint success;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            char infoLog[512];
            glGetShaderInfoLog(shader, 512, NULL, infoLog);
            std::cerr << "Shader compilation failed: " << infoLog << std::endl;
        }
        
        return shader;
    }
};

/**
 * Main application class managing the portal birthday card animation
 */
class PortalBirthdayCard {
private:
    GLFWwindow* window;
    std::vector<Particle> particles;
    
    // Shader programs
    std::unique_ptr<Shader> particleShader;
    std::unique_ptr<Shader> cardShader;
    std::unique_ptr<Shader> textShader;
    
    // OpenGL objects
    GLuint particleVAO, particleVBO;
    GLuint cardVAO, cardVBO;
    GLuint textVAO, textVBO;
    
    // Animation state
    float animationTime;
    float cardEmergenceTime;
    float cardOpeningTime;
    bool cardEmerged;
    bool cardOpened;
    
    // Card geometry
    std::vector<float> cardVertices;
    std::vector<float> textVertices;

public:
    PortalBirthdayCard() : animationTime(0.0f), cardEmergenceTime(0.0f), 
                          cardOpeningTime(0.0f), cardEmerged(false), cardOpened(false) {
        initWindow();
        initOpenGL();
        initShaders();
        initParticles();
        initCard();
        initText();
    }
    
    ~PortalBirthdayCard() {
        cleanup();
    }
    
    /**
     * Initialize GLFW window
     */
    void initWindow() {
        glfwInit();
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_SAMPLES, 4); // Anti-aliasing
        
        window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Portal Birthday Card", NULL, NULL);
        if (!window) {
            std::cerr << "Failed to create GLFW window" << std::endl;
            glfwTerminate();
            exit(-1);
        }
        
        glfwMakeContextCurrent(window);
        glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
        
        if (glewInit() != GLEW_OK) {
            std::cerr << "Failed to initialize GLEW" << std::endl;
            exit(-1);
        }
    }
    
    /**
     * Initialize OpenGL settings
     */
    void initOpenGL() {
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_MULTISAMPLE);
        glClearColor(COLOR_BLACK.r, COLOR_BLACK.g, COLOR_BLACK.b, 1.0f);
    }
    
    /**
     * Initialize shader programs
     */
    void initShaders() {
        // Particle shader for portal effect
        std::string particleVertexShader = R"(
            #version 330 core
            layout (location = 0) in vec3 aPos;
            layout (location = 1) in vec3 aColor;
            layout (location = 2) in float aSize;
            
            uniform mat4 projection;
            uniform mat4 view;
            
            out vec3 particleColor;
            
            void main() {
                gl_Position = projection * view * vec4(aPos, 1.0);
                gl_PointSize = aSize;
                particleColor = aColor;
            }
        )";
        
        std::string particleFragmentShader = R"(
            #version 330 core
            in vec3 particleColor;
            out vec4 FragColor;
            
            void main() {
                vec2 coord = gl_PointCoord - vec2(0.5);
                float dist = length(coord);
                if (dist > 0.5) discard;
                
                float alpha = 1.0 - (dist * 2.0);
                alpha = pow(alpha, 2.0);
                
                FragColor = vec4(particleColor, alpha);
            }
        )";
        
        // Card shader
        std::string cardVertexShader = R"(
            #version 330 core
            layout (location = 0) in vec3 aPos;
            layout (location = 1) in vec3 aNormal;
            
            uniform mat4 model;
            uniform mat4 view;
            uniform mat4 projection;
            
            out vec3 FragPos;
            out vec3 Normal;
            
            void main() {
                FragPos = vec3(model * vec4(aPos, 1.0));
                Normal = mat3(transpose(inverse(model))) * aNormal;
                gl_Position = projection * view * vec4(FragPos, 1.0);
            }
        )";
        
        std::string cardFragmentShader = R"(
            #version 330 core
            in vec3 FragPos;
            in vec3 Normal;
            
            uniform vec3 cardColor;
            uniform vec3 lightPos;
            uniform float time;
            
            out vec4 FragColor;
            
            void main() {
                vec3 lightColor = vec3(1.0, 0.9, 1.0);
                vec3 lightDir = normalize(lightPos - FragPos);
                
                float diff = max(dot(Normal, lightDir), 0.0);
                vec3 diffuse = diff * lightColor;
                
                vec3 ambient = 0.3 * lightColor;
                vec3 result = (ambient + diffuse) * cardColor;
                
                // Add subtle shimmer effect
                float shimmer = sin(time * 2.0 + FragPos.x * 10.0) * 0.1 + 0.9;
                result *= shimmer;
                
                FragColor = vec4(result, 1.0);
            }
        )";
        
        // Text shader (simple colored quads)
        std::string textVertexShader = R"(
            #version 330 core
            layout (location = 0) in vec3 aPos;
            
            uniform mat4 model;
            uniform mat4 view;
            uniform mat4 projection;
            
            void main() {
                gl_Position = projection * view * model * vec4(aPos, 1.0);
            }
        )";
        
        std::string textFragmentShader = R"(
            #version 330 core
            uniform vec3 textColor;
            uniform float alpha;
            
            out vec4 FragColor;
            
            void main() {
                FragColor = vec4(textColor, alpha);
            }
        )";
        
        particleShader = std::make_unique<Shader>(particleVertexShader, particleFragmentShader);
        cardShader = std::make_unique<Shader>(cardVertexShader, cardFragmentShader);
        textShader = std::make_unique<Shader>(textVertexShader, textFragmentShader);
    }
    
    /**
     * Initialize particle system for portal effect
     */
    void initParticles() {
        particles.resize(MAX_PARTICLES);
        for (int i = 0; i < MAX_PARTICLES; ++i) {
            resetParticle(particles[i]);
        }
        
        // Generate particle vertex data
        std::vector<float> particleData;
        for (const auto& particle : particles) {
            // Position
            particleData.push_back(particle.position.x);
            particleData.push_back(particle.position.y);
            particleData.push_back(particle.position.z);
            // Color
            particleData.push_back(particle.color.r);
            particleData.push_back(particle.color.g);
            particleData.push_back(particle.color.b);
            // Size
            particleData.push_back(particle.size);
        }
        
        glGenVertexArrays(1, &particleVAO);
        glGenBuffers(1, &particleVBO);
        
        glBindVertexArray(particleVAO);
        glBindBuffer(GL_ARRAY_BUFFER, particleVBO);
        glBufferData(GL_ARRAY_BUFFER, particleData.size() * sizeof(float), particleData.data(), GL_DYNAMIC_DRAW);
        
        // Position attribute
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        // Color attribute
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        // Size attribute
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(6 * sizeof(float)));
        glEnableVertexAttribArray(2);
        
        glBindVertexArray(0);
    }
    
    /**
     * Initialize card geometry
     */
    void initCard() {
        // Create a simple card (two quads that can open like a book)
        cardVertices = {
            // Left side of card (back)
            -0.3f, -0.4f, 0.0f,  0.0f, 0.0f, 1.0f,  // Bottom left
             0.0f, -0.4f, 0.0f,  0.0f, 0.0f, 1.0f,  // Bottom right
             0.0f,  0.4f, 0.0f,  0.0f, 0.0f, 1.0f,  // Top right
            -0.3f,  0.4f, 0.0f,  0.0f, 0.0f, 1.0f,  // Top left
            
            // Right side of card (front)
             0.0f, -0.4f, 0.0f,  0.0f, 0.0f, 1.0f,  // Bottom left
             0.3f, -0.4f, 0.0f,  0.0f, 0.0f, 1.0f,  // Bottom right
             0.3f,  0.4f, 0.0f,  0.0f, 0.0f, 1.0f,  // Top right
             0.0f,  0.4f, 0.0f,  0.0f, 0.0f, 1.0f,  // Top left
        };
        
        glGenVertexArrays(1, &cardVAO);
        glGenBuffers(1, &cardVBO);
        
        glBindVertexArray(cardVAO);
        glBindBuffer(GL_ARRAY_BUFFER, cardVBO);
        glBufferData(GL_ARRAY_BUFFER, cardVertices.size() * sizeof(float), cardVertices.data(), GL_STATIC_DRAW);
        
        // Position attribute
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        // Normal attribute
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        
        glBindVertexArray(0);
    }
    
    /**
     * Initialize text geometry for "Happy Birthday LQB"
     */
    void initText() {
        // Simple geometric representation of letters
        // This creates basic letter shapes using line segments
        textVertices = {
            // H
            -0.8f, -0.2f, 0.01f,  -0.8f,  0.2f, 0.01f,
            -0.8f,  0.0f, 0.01f,  -0.7f,  0.0f, 0.01f,
            -0.7f, -0.2f, 0.01f,  -0.7f,  0.2f, 0.01f,
            
            // A
            -0.6f, -0.2f, 0.01f,  -0.55f, 0.2f, 0.01f,
            -0.55f, 0.2f, 0.01f,  -0.5f, -0.2f, 0.01f,
            -0.575f, 0.0f, 0.01f, -0.525f, 0.0f, 0.01f,
            
            // P
            -0.4f, -0.2f, 0.01f,  -0.4f,  0.2f, 0.01f,
            -0.4f,  0.2f, 0.01f,  -0.3f,  0.2f, 0.01f,
            -0.3f,  0.2f, 0.01f,  -0.3f,  0.0f, 0.01f,
            -0.3f,  0.0f, 0.01f,  -0.4f,  0.0f, 0.01f,
            
            // P
            -0.2f, -0.2f, 0.01f,  -0.2f,  0.2f, 0.01f,
            -0.2f,  0.2f, 0.01f,  -0.1f,  0.2f, 0.01f,
            -0.1f,  0.2f, 0.01f,  -0.1f,  0.0f, 0.01f,
            -0.1f,  0.0f, 0.01f,  -0.2f,  0.0f, 0.01f,
            
            // Y
             0.0f, -0.2f, 0.01f,   0.05f, 0.0f, 0.01f,
             0.05f, 0.0f, 0.01f,   0.05f, 0.2f, 0.01f,
             0.05f, 0.0f, 0.01f,   0.1f,  0.2f, 0.01f,
        };
        
        glGenVertexArrays(1, &textVAO);
        glGenBuffers(1, &textVBO);
        
        glBindVertexArray(textVAO);
        glBindBuffer(GL_ARRAY_BUFFER, textVBO);
        glBufferData(GL_ARRAY_BUFFER, textVertices.size() * sizeof(float), textVertices.data(), GL_STATIC_DRAW);
        
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        
        glBindVertexArray(0);
    }
    
    /**
     * Reset particle to initial state for portal effect
     */
    void resetParticle(Particle& particle) {
        particle.angle = static_cast<float>(rand()) / RAND_MAX * 2.0f * PI;
        particle.radius = 0.1f + (static_cast<float>(rand()) / RAND_MAX) * 0.3f;
        particle.position.x = cos(particle.angle) * particle.radius;
        particle.position.y = sin(particle.angle) * particle.radius;
        particle.position.z = -2.0f + (static_cast<float>(rand()) / RAND_MAX) * 0.5f;
        
        particle.velocity = glm::vec3(
            (static_cast<float>(rand()) / RAND_MAX - 0.5f) * 0.02f,
            (static_cast<float>(rand()) / RAND_MAX - 0.5f) * 0.02f,
            0.01f + (static_cast<float>(rand()) / RAND_MAX) * 0.02f
        );
        
        particle.life = 1.0f;
        particle.size = 3.0f + (static_cast<float>(rand()) / RAND_MAX) * 5.0f;
        
        // Randomize between purple and blue colors
        if (rand() % 2) {
            particle.color = COLOR_PURPLE + (COLOR_LIGHT_PURPLE - COLOR_PURPLE) * (static_cast<float>(rand()) / RAND_MAX);
        } else {
            particle.color = COLOR_BLUE + (COLOR_LIGHT_BLUE - COLOR_BLUE) * (static_cast<float>(rand()) / RAND_MAX);
        }
    }
    
    /**
     * Update particle system
     */
    void updateParticles(float deltaTime) {
        for (auto& particle : particles) {
            // Update position
            particle.position += particle.velocity * deltaTime * 60.0f;
            
            // Update spiral motion
            particle.angle += deltaTime * 2.0f;
            particle.radius += deltaTime * 0.1f;
            
            // Spiral effect
            particle.position.x = cos(particle.angle) * particle.radius;
            particle.position.y = sin(particle.angle) * particle.radius;
            
            // Update life
            particle.life -= deltaTime * 0.5f;
            
            // Reset particle if dead or too far
            if (particle.life <= 0.0f || particle.position.z > 2.0f) {
                resetParticle(particle);
            }
        }
    }
    
    /**
     * Update card animation based on time
     */
    void updateCardAnimation(float deltaTime) {
        animationTime += deltaTime;
        
        // Card emergence phase (0-3 seconds)
        if (animationTime > 2.0f && !cardEmerged) {
            cardEmergenceTime += deltaTime;
            if (cardEmergenceTime > 3.0f) {
                cardEmerged = true;
            }
        }
        
        // Card opening phase (after emergence)
        if (cardEmerged && !cardOpened) {
            cardOpeningTime += deltaTime;
            if (cardOpeningTime > 2.0f) {
                cardOpened = true;
            }
        }
    }
    
    /**
     * Render the portal particle effect
     */
    void renderPortal(const glm::mat4& view, const glm::mat4& projection) {
        particleShader->use();
        particleShader->setMatrix4("view", view);
        particleShader->setMatrix4("projection", projection);
        
        // Update particle vertex buffer
        std::vector<float> particleData;
        for (const auto& particle : particles) {
            particleData.push_back(particle.position.x);
            particleData.push_back(particle.position.y);
            particleData.push_back(particle.position.z);
            particleData.push_back(particle.color.r * particle.life);
            particleData.push_back(particle.color.g * particle.life);
            particleData.push_back(particle.color.b * particle.life);
            particleData.push_back(particle.size * particle.life);
        }
        
        glBindBuffer(GL_ARRAY_BUFFER, particleVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, particleData.size() * sizeof(float), particleData.data());
        
        glEnable(GL_PROGRAM_POINT_SIZE);
        glBindVertexArray(particleVAO);
        glDrawArrays(GL_POINTS, 0, MAX_PARTICLES);
        glBindVertexArray(0);
        glDisable(GL_PROGRAM_POINT_SIZE);
    }
    
    /**
     * Render the birthday card
     */
    void renderCard(const glm::mat4& view, const glm::mat4& projection) {
        if (cardEmergenceTime <= 0.0f) return;
        
        cardShader->use();
        cardShader->setMatrix4("view", view);
        cardShader->setMatrix4("projection", projection);
        cardShader->setVec3("lightPos", glm::vec3(0.0f, 2.0f, 3.0f));
        cardShader->setFloat("time", animationTime);
        
        // Card emergence animation
        float emergenceProgress = std::min(cardEmergenceTime / 3.0f, 1.0f);
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, -0.8f + emergenceProgress * 0.8f, -1.5f + emergenceProgress * 1.0f));
        model = glm::scale(model, glm::vec3(emergenceProgress * 2.0f));
        
        // Left side of card (back cover)
        cardShader->setMatrix4("model", model);
        cardShader->setVec3("cardColor", COLOR_PURPLE);
        
        glBindVertexArray(cardVAO);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
        
        // Right side of card (front cover) - opens if card opening has started
        glm::mat4 rightModel = model;
        if (cardOpened || cardOpeningTime > 0.0f) {
            float openingProgress = std::min(cardOpeningTime / 2.0f, 1.0f);
            float openingAngle = openingProgress * PI * 0.8f; // Open to ~144 degrees
            
            // Rotate around the spine (y-axis)
            rightModel = glm::translate(rightModel, glm::vec3(0.0f, 0.0f, 0.0f));
            rightModel = glm::rotate(rightModel, openingAngle, glm::vec3(0.0f, 1.0f, 0.0f));
        }
        
        cardShader->setMatrix4("model", rightModel);
        cardShader->setVec3("cardColor", COLOR_BLUE);
        glDrawArrays(GL_TRIANGLE_FAN, 4, 4);
        glBindVertexArray(0);
    }
    
    /**
     * Render the birthday text
     */
    void renderText(const glm::mat4& view, const glm::mat4& projection) {
        if (!cardOpened && cardOpeningTime < 1.0f) return;
        
        textShader->use();
        textShader->setMatrix4("view", view);
        textShader->setMatrix4("projection", projection);
        
        float textAlpha = cardOpened ? 1.0f : (cardOpeningTime - 1.0f);
        textAlpha = std::max(0.0f, std::min(1.0f, textAlpha));
        
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, 0.0f, -0.4f));
        model = glm::scale(model, glm::vec3(1.5f));
        
        textShader->setMatrix4("model", model);
        textShader->setVec3("textColor", COLOR_LIGHT_BLUE);
        textShader->setFloat("alpha", textAlpha);
        
        glBindVertexArray(textVAO);
        glLineWidth(3.0f);
        glDrawArrays(GL_LINES, 0, textVertices.size() / 3);
        glBindVertexArray(0);
    }
    
    /**
     * Main render function
     */
    void render() {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        // Set up view and projection matrices
        glm::mat4 view = glm::lookAt(
            glm::vec3(0.0f, 0.0f, 3.0f),  // Camera position
            glm::vec3(0.0f, 0.0f, 0.0f),  // Look at origin
            glm::vec3(0.0f, 1.0f, 0.0f)   // Up vector
        );
        
        glm::mat4 projection = glm::perspective(
            glm::radians(45.0f),
            (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT,
            0.1f, 100.0f
        );
        
        // Render portal effect first (background)
        renderPortal(view, projection);
        
        // Render card
        renderCard(view, projection);
        
        // Render text last (foreground)
        renderText(view, projection);
        
        glfwSwapBuffers(window);
    }
    
    /**
     * Main application loop
     */
    void run() {
        float lastFrame = 0.0f;
        
        while (!glfwWindowShouldClose(window)) {
            float currentFrame = glfwGetTime();
            float deltaTime = currentFrame - lastFrame;
            lastFrame = currentFrame;
            
            // Process input
            processInput();
            
            // Update animations
            updateParticles(deltaTime);
            updateCardAnimation(deltaTime);
            
            // Render frame
            render();
            
            glfwPollEvents();
        }
    }
    
    /**
     * Process keyboard input
     */
    void processInput() {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, true);
        }
        
        // Reset animation with SPACE key
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
            animationTime = 0.0f;
            cardEmergenceTime = 0.0f;
            cardOpeningTime = 0.0f;
            cardEmerged = false;
            cardOpened = false;
        }
    }
    
    /**
     * Cleanup OpenGL resources
     */
    void cleanup() {
        glDeleteVertexArrays(1, &particleVAO);
        glDeleteBuffers(1, &particleVBO);
        glDeleteVertexArrays(1, &cardVAO);
        glDeleteBuffers(1, &cardVBO);
        glDeleteVertexArrays(1, &textVAO);
        glDeleteBuffers(1, &textVBO);
        
        if (particleShader) {
            glDeleteProgram(particleShader->programID);
        }
        if (cardShader) {
            glDeleteProgram(cardShader->programID);
        }
        if (textShader) {
            glDeleteProgram(textShader->programID);
        }
        
        glfwTerminate();
    }
    
    /**
     * GLFW framebuffer resize callback
     */
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height) {
        glViewport(0, 0, width, height);
    }
};

/**
 * Enhanced text rendering system for better typography
 */
class TextRenderer {
private:
    GLuint textVAO, textVBO;
    std::unique_ptr<Shader> textShader;
    
public:
    TextRenderer() {
        initTextRenderer();
    }
    
    ~TextRenderer() {
        glDeleteVertexArrays(1, &textVAO);
        glDeleteBuffers(1, &textVBO);
    }
    
    /**
     * Initialize enhanced text rendering system
     */
    void initTextRenderer() {
        std::string vertexShader = R"(
            #version 330 core
            layout (location = 0) in vec3 aPos;
            layout (location = 1) in vec2 aTexCoord;
            
            uniform mat4 model;
            uniform mat4 view;
            uniform mat4 projection;
            
            out vec2 TexCoord;
            
            void main() {
                gl_Position = projection * view * model * vec4(aPos, 1.0);
                TexCoord = aTexCoord;
            }
        )";
        
        std::string fragmentShader = R"(
            #version 330 core
            in vec2 TexCoord;
            
            uniform vec3 textColor;
            uniform float alpha;
            uniform float time;
            
            out vec4 FragColor;
            
            void main() {
                // Create a glow effect
                vec2 center = vec2(0.5, 0.5);
                float dist = distance(TexCoord, center);
                float glow = 1.0 - smoothstep(0.0, 0.5, dist);
                
                // Add pulsing effect
                float pulse = sin(time * 3.0) * 0.2 + 0.8;
                
                vec3 finalColor = textColor * glow * pulse;
                FragColor = vec4(finalColor, alpha * glow);
            }
        )";
        
        textShader = std::make_unique<Shader>(vertexShader, fragmentShader);
        
        glGenVertexArrays(1, &textVAO);
        glGenBuffers(1, &textVBO);
    }
    
    /**
     * Render 3D extruded text with modern styling
     */
    void renderText3D(const std::string& text, const glm::mat4& view, const glm::mat4& projection, 
                     const glm::vec3& position, const glm::vec3& color, float time, float alpha) {
        textShader->use();
        textShader->setMatrix4("view", view);
        textShader->setMatrix4("projection", projection);
        textShader->setVec3("textColor", color);
        textShader->setFloat("alpha", alpha);
        textShader->setFloat("time", time);
        
        // Create 3D extruded letters for "HAPPY BIRTHDAY LQB"
        std::vector<float> vertices = createModernLetters(text);
        
        glBindVertexArray(textVAO);
        glBindBuffer(GL_ARRAY_BUFFER, textVBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);
        
        // Position attribute
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        // Texture coordinate attribute
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, position);
        model = glm::scale(model, glm::vec3(0.8f, 0.8f, 0.1f));
        
        textShader->setMatrix4("model", model);
        
        glDrawArrays(GL_TRIANGLES, 0, vertices.size() / 5);
        glBindVertexArray(0);
    }
    
private:
    /**
     * Create modern, geometric letter shapes
     */
    std::vector<float> createModernLetters(const std::string& text) {
        std::vector<float> vertices;
        float xOffset = -1.5f;  // Starting position for text
        float letterWidth = 0.3f;
        float letterSpacing = 0.35f;
        
        for (char c : text) {
            switch (c) {
                case 'H':
                    addLetterH(vertices, xOffset);
                    break;
                case 'A':
                    addLetterA(vertices, xOffset);
                    break;
                case 'P':
                    addLetterP(vertices, xOffset);
                    break;
                case 'Y':
                    addLetterY(vertices, xOffset);
                    break;
                case 'B':
                    addLetterB(vertices, xOffset);
                    break;
                case 'I':
                    addLetterI(vertices, xOffset);
                    break;
                case 'R':
                    addLetterR(vertices, xOffset);
                    break;
                case 'T':
                    addLetterT(vertices, xOffset);
                    break;
                case 'D':
                    addLetterD(vertices, xOffset);
                    break;
                case 'L':
                    addLetterL(vertices, xOffset);
                    break;
                case 'Q':
                    addLetterQ(vertices, xOffset);
                    break;
                case ' ':
                    // Space - just advance position
                    break;
                default:
                    // Unknown character - skip
                    break;
            }
            xOffset += letterSpacing;
        }
        
        return vertices;
    }
    
    /**
     * Helper functions to create individual letters as triangulated meshes
     */
    void addLetterH(std::vector<float>& vertices, float xOffset) {
        // Left vertical bar
        addRectangle(vertices, xOffset, -0.4f, 0.05f, 0.8f, 0.0f);
        // Right vertical bar
        addRectangle(vertices, xOffset + 0.2f, -0.4f, 0.05f, 0.8f, 0.0f);
        // Horizontal crossbar
        addRectangle(vertices, xOffset, -0.05f, 0.25f, 0.1f, 0.0f);
    }
    
    void addLetterA(std::vector<float>& vertices, float xOffset) {
        // Left diagonal
        addRotatedRectangle(vertices, xOffset + 0.05f, 0.0f, 0.05f, 0.5f, -0.3f, 0.0f);
        // Right diagonal
        addRotatedRectangle(vertices, xOffset + 0.2f, 0.0f, 0.05f, 0.5f, 0.3f, 0.0f);
        // Crossbar
        addRectangle(vertices, xOffset + 0.06f, -0.1f, 0.14f, 0.05f, 0.0f);
    }
    
    void addLetterP(std::vector<float>& vertices, float xOffset) {
        // Vertical bar
        addRectangle(vertices, xOffset, -0.4f, 0.05f, 0.8f, 0.0f);
        // Top horizontal
        addRectangle(vertices, xOffset, 0.3f, 0.2f, 0.05f, 0.0f);
        // Middle horizontal
        addRectangle(vertices, xOffset, -0.05f, 0.15f, 0.05f, 0.0f);
        // Right vertical (top half)
        addRectangle(vertices, xOffset + 0.2f, 0.0f, 0.05f, 0.35f, 0.0f);
    }
    
    void addLetterY(std::vector<float>& vertices, float xOffset) {
        // Left diagonal (top half)
        addRotatedRectangle(vertices, xOffset + 0.05f, 0.15f, 0.05f, 0.3f, -0.5f, 0.0f);
        // Right diagonal (top half)
        addRotatedRectangle(vertices, xOffset + 0.2f, 0.15f, 0.05f, 0.3f, 0.5f, 0.0f);
        // Vertical stem (bottom half)
        addRectangle(vertices, xOffset + 0.1f, -0.4f, 0.05f, 0.4f, 0.0f);
    }
    
    void addLetterB(std::vector<float>& vertices, float xOffset) {
        // Vertical bar
        addRectangle(vertices, xOffset, -0.4f, 0.05f, 0.8f, 0.0f);
        // Top arc (simplified as rectangles)
        addRectangle(vertices, xOffset, 0.3f, 0.15f, 0.05f, 0.0f);
        addRectangle(vertices, xOffset + 0.15f, 0.1f, 0.05f, 0.25f, 0.0f);
        addRectangle(vertices, xOffset, -0.05f, 0.2f, 0.05f, 0.0f);
        // Bottom arc
        addRectangle(vertices, xOffset + 0.2f, -0.3f, 0.05f, 0.25f, 0.0f);
        addRectangle(vertices, xOffset, -0.4f, 0.2f, 0.05f, 0.0f);
    }
    
    void addLetterI(std::vector<float>& vertices, float xOffset) {
        // Vertical bar
        addRectangle(vertices, xOffset + 0.1f, -0.4f, 0.05f, 0.8f, 0.0f);
        // Top horizontal
        addRectangle(vertices, xOffset, 0.3f, 0.25f, 0.05f, 0.0f);
        // Bottom horizontal
        addRectangle(vertices, xOffset, -0.4f, 0.25f, 0.05f, 0.0f);
    }
    
    void addLetterR(std::vector<float>& vertices, float xOffset) {
        // Vertical bar
        addRectangle(vertices, xOffset, -0.4f, 0.05f, 0.8f, 0.0f);
        // Top horizontal
        addRectangle(vertices, xOffset, 0.3f, 0.2f, 0.05f, 0.0f);
        // Right vertical (top portion)
        addRectangle(vertices, xOffset + 0.2f, 0.05f, 0.05f, 0.3f, 0.0f);
        // Middle horizontal
        addRectangle(vertices, xOffset, -0.05f, 0.15f, 0.05f, 0.0f);
        // Diagonal leg
        addRotatedRectangle(vertices, xOffset + 0.15f, -0.2f, 0.05f, 0.3f, 0.8f, 0.0f);
    }
    
    void addLetterT(std::vector<float>& vertices, float xOffset) {
        // Vertical bar
        addRectangle(vertices, xOffset + 0.1f, -0.4f, 0.05f, 0.75f, 0.0f);
        // Top horizontal
        addRectangle(vertices, xOffset, 0.3f, 0.25f, 0.05f, 0.0f);
    }
    
    void addLetterD(std::vector<float>& vertices, float xOffset) {
        // Vertical bar
        addRectangle(vertices, xOffset, -0.4f, 0.05f, 0.8f, 0.0f);
        // Top horizontal
        addRectangle(vertices, xOffset, 0.3f, 0.15f, 0.05f, 0.0f);
        // Bottom horizontal
        addRectangle(vertices, xOffset, -0.4f, 0.15f, 0.05f, 0.0f);
        // Right curved edge (simplified)
        addRectangle(vertices, xOffset + 0.15f, -0.3f, 0.05f, 0.6f, 0.0f);
    }
    
    void addLetterL(std::vector<float>& vertices, float xOffset) {
        // Vertical bar
        addRectangle(vertices, xOffset, -0.4f, 0.05f, 0.8f, 0.0f);
        // Bottom horizontal
        addRectangle(vertices, xOffset, -0.4f, 0.2f, 0.05f, 0.0f);
    }
    
    void addLetterQ(std::vector<float>& vertices, float xOffset) {
        // Outer square (simplified circle)
        addRectangle(vertices, xOffset, -0.4f, 0.05f, 0.8f, 0.0f);  // Left
        addRectangle(vertices, xOffset + 0.2f, -0.4f, 0.05f, 0.8f, 0.0f);  // Right
        addRectangle(vertices, xOffset, 0.3f, 0.25f, 0.05f, 0.0f);  // Top
        addRectangle(vertices, xOffset, -0.4f, 0.25f, 0.05f, 0.0f);  // Bottom
        // Diagonal tail
        addRotatedRectangle(vertices, xOffset + 0.15f, -0.3f, 0.05f, 0.2f, 0.7f, 0.0f);
    }
    
    /**
     * Add a rectangle to the vertex array
     */
    void addRectangle(std::vector<float>& vertices, float x, float y, float width, float height, float z) {
        // Two triangles forming a rectangle
        // Triangle 1
        vertices.insert(vertices.end(), {
            x, y, z, 0.0f, 0.0f,                    // Bottom-left
            x + width, y, z, 1.0f, 0.0f,           // Bottom-right
            x + width, y + height, z, 1.0f, 1.0f   // Top-right
        });
        
        // Triangle 2
        vertices.insert(vertices.end(), {
            x, y, z, 0.0f, 0.0f,                    // Bottom-left
            x + width, y + height, z, 1.0f, 1.0f,  // Top-right
            x, y + height, z, 0.0f, 1.0f           // Top-left
        });
    }
    
    /**
     * Add a rotated rectangle to the vertex array
     */
    void addRotatedRectangle(std::vector<float>& vertices, float centerX, float centerY, 
                           float width, float height, float angle, float z) {
        float cos_a = cos(angle);
        float sin_a = sin(angle);
        float hw = width * 0.5f;
        float hh = height * 0.5f;
        
        // Calculate rotated corners
        float x1 = centerX + (-hw * cos_a - (-hh) * sin_a);
        float y1 = centerY + (-hw * sin_a + (-hh) * cos_a);
        float x2 = centerX + (hw * cos_a - (-hh) * sin_a);
        float y2 = centerY + (hw * sin_a + (-hh) * cos_a);
        float x3 = centerX + (hw * cos_a - hh * sin_a);
        float y3 = centerY + (hw * sin_a + hh * cos_a);
        float x4 = centerX + (-hw * cos_a - hh * sin_a);
        float y4 = centerY + (-hw * sin_a + hh * cos_a);
        
        // Triangle 1
        vertices.insert(vertices.end(), {
            x1, y1, z, 0.0f, 0.0f,
            x2, y2, z, 1.0f, 0.0f,
            x3, y3, z, 1.0f, 1.0f
        });
        
        // Triangle 2
        vertices.insert(vertices.end(), {
            x1, y1, z, 0.0f, 0.0f,
            x3, y3, z, 1.0f, 1.0f,
            x4, y4, z, 0.0f, 1.0f
        });
    }
};

/**
 * Main application entry point
 */
int main() {
    try {
        PortalBirthdayCard app;
        std::cout << "Portal Birthday Card Animation" << std::endl;
        std::cout << "Controls:" << std::endl;
        std::cout << "  ESC - Exit application" << std::endl;
        std::cout << "  SPACE - Restart animation" << std::endl;
        std::cout << "Enjoy the magical birthday surprise!" << std::endl;
        
        app.run();
        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "Application error: " << e.what() << std::endl;
        return -1;
    }
}