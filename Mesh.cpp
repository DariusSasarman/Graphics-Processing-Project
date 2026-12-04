#include "Mesh.hpp"
namespace gps {

	/* Mesh Constructor */
	Mesh::Mesh(std::vector<Vertex> vertices, std::vector<GLuint> indices, std::vector<Texture> textures, Material material) {

		this->vertices = vertices;
		this->indices = indices;
		this->textures = textures;
		this->material = material;

		this->setupMesh();
	}

	Buffers Mesh::getBuffers() {
	    return this->buffers;
	}

	/* Mesh drawing function - also applies associated textures */
	void Mesh::Draw(gps::Shader shader)	{

		shader.useShaderProgram();

		bool hasDiffuseTexture = false;
		bool hasSpecularTexture = false;
		for (const auto& texture : textures) {
			hasDiffuseTexture |= texture.type == "diffuseTexture";
			hasSpecularTexture |= texture.type == "specularTexture";
		}
		glUniform1i(glGetUniformLocation(shader.shaderProgram, "hasDiffuseTexture"), hasDiffuseTexture);
		glUniform1i(glGetUniformLocation(shader.shaderProgram, "hasSpecularTexture"), hasSpecularTexture);
		glUniform1i(glGetUniformLocation(shader.shaderProgram, "twoSided"), material.alphaCutout);
		glUniform3f(glGetUniformLocation(shader.shaderProgram, "materialDiffuse"), material.diffuse.x, material.diffuse.y, material.diffuse.z);
		glUniform3f(glGetUniformLocation(shader.shaderProgram, "materialSpecular"), material.specular.x, material.specular.y, material.specular.z);
		glUniform3f(glGetUniformLocation(shader.shaderProgram, "materialEmission"), material.emission.x, material.emission.y, material.emission.z);
		glUniform1f(glGetUniformLocation(shader.shaderProgram, "materialOpacity"), material.opacity);
		if (material.opacity < 1.0f) {
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			glDepthMask(GL_FALSE);
		}

		//set textures
		for (GLuint i = 0; i < textures.size(); i++) {

			glActiveTexture(GL_TEXTURE0 + i);
			glUniform1i(glGetUniformLocation(shader.shaderProgram, this->textures[i].type.c_str()), i);
			glBindTexture(GL_TEXTURE_2D, this->textures[i].id);
		}

		if (material.alphaCutout) {
			glEnable(GL_POLYGON_OFFSET_FILL);
			glPolygonOffset(-1.0f, -1.0f);
		}
		GLboolean cullingEnabled = GL_FALSE;
		if (material.alphaCutout) {
			cullingEnabled = glIsEnabled(GL_CULL_FACE);
			glDisable(GL_CULL_FACE);
		}

		glBindVertexArray(this->buffers.VAO);
		glDrawElements(GL_TRIANGLES, (GLsizei)this->indices.size(), GL_UNSIGNED_INT, 0);
		glBindVertexArray(0);

		if (material.alphaCutout && cullingEnabled) {
			glEnable(GL_CULL_FACE);
		}
		if (material.alphaCutout) {
			glDisable(GL_POLYGON_OFFSET_FILL);
		}

        for(GLuint i = 0; i < this->textures.size(); i++) {

            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(GL_TEXTURE_2D, 0);
        }

        if (material.opacity < 1.0f) {
        	glDepthMask(GL_TRUE);
        	glDisable(GL_BLEND);
        }

    }

	// Initializes all the buffer objects/arrays
	void Mesh::setupMesh() {

		// Create buffers/arrays
		glGenVertexArrays(1, &this->buffers.VAO);
		glGenBuffers(1, &this->buffers.VBO);
		glGenBuffers(1, &this->buffers.EBO);

		glBindVertexArray(this->buffers.VAO);
		// Load data into vertex buffers
		glBindBuffer(GL_ARRAY_BUFFER, this->buffers.VBO);
		glBufferData(GL_ARRAY_BUFFER, this->vertices.size() * sizeof(Vertex), &this->vertices[0], GL_STATIC_DRAW);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, this->buffers.EBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, this->indices.size() * sizeof(GLuint), &this->indices[0], GL_STATIC_DRAW);

		// Set the vertex attribute pointers
		// Vertex Positions
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)0);
		// Vertex Normals
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, Normal));
		// Vertex Texture Coords
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, TexCoords));

		glBindVertexArray(0);
	}
}
