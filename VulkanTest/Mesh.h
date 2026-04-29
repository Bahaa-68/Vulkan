#pragma once
#define GLFW_INCLUDE_VULKAN
#include<GLFW/glfw3.h>

#include "Header.h"
#include<vector>

class Mesh
{
public:
	Mesh();
	Mesh(VkPhysicalDevice newPhysicalDevice,VkDevice newDevice, VkQueue transferQueue, VkCommandPool transferCommandPool, std::vector<vertex>* vertices, std::vector<uint32_t>* indices);

	int getVerticesCount();
	VkBuffer getVertexBuffer();

	int getindicesCount();
	VkBuffer getIndexBuffer();

	void destroyBuffer();
private:
	int vertexCount;
	VkBuffer vertexBuffer;
	VkDeviceMemory vertexBufferMemory;
	VkPhysicalDevice physicalDevice;
	VkDevice device;
	
	int indexCount;
	VkBuffer indexBuffer;
	VkDeviceMemory indexBufferMemory;

	void createVertexBuffer(VkQueue transferQueue, VkCommandPool transferCommandPool, std::vector<vertex>* vertices);
	void createIndexBuffer(VkQueue transferQueue, VkCommandPool transferCommandPool, std::vector<uint32_t>* indices);

};

