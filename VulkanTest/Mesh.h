#pragma once
#define GLFW_INCLUDE_VULKAN
#include<GLFW/glfw3.h>

#include "Header.h"
#include<vector>

class Mesh
{
public:
	Mesh();
	Mesh(VkPhysicalDevice newPhysicalDevice,VkDevice newDevice, std::vector<vertex>* vertices);

	int getVerticesCount();
	VkBuffer getVertexBuffer();

	void destroyVertexBuffer();
private:
	int vertexCount;
	VkBuffer vertexBuffer;
	VkDeviceMemory vertexBufferMemory;
	VkPhysicalDevice physicalDevice;
	VkDevice device;

	void createVertexBuffer(std::vector<vertex>* vertices);


};

