#include "Mesh.h"
#include"Header.h"
Mesh::Mesh() {

}
struct a { int a; };
struct a* a;

Mesh::Mesh(VkPhysicalDevice newPhysicalDevice, VkDevice newDevice, std::vector<vertex>* vertices)
{
	vertexCount = vertices->size();
	physicalDevice = newPhysicalDevice;
	device = newDevice;
	createVertexBuffer(vertices);
}

int Mesh::getVerticesCount()
{
	return vertexCount;
}

VkBuffer Mesh::getVertexBuffer()
{
	return vertexBuffer;
}

void Mesh::destroyVertexBuffer()
{
	vkDestroyBuffer(device, vertexBuffer, nullptr);
	vkFreeMemory(device, vertexBufferMemory, nullptr); 
}

void Mesh::createVertexBuffer(std::vector<vertex>* vertices)
{
	VkDeviceSize bufferSize = sizeof(vertex) * vertices->size();

	createBuffer(physicalDevice, device, bufferSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &vertexBuffer, &vertexBufferMemory);
	
	void* data;
	vkMapMemory(device, vertexBufferMemory, 0,bufferSize, 0, &data);
	memcpy(data, vertices->data(), bufferSize);
	vkUnmapMemory(device, vertexBufferMemory);
	
}

