#pragma once
#include<fstream>
#include<iostream>
#include<vector>
//#include<vector>
#include<glm/glm.hpp>
#include"Mesh.h"
const std::vector<const char*> deviceExtensions = {
	VK_KHR_SWAPCHAIN_EXTENSION_NAME
};

struct QueFamilyIndices {
	int qGraphicsInedxs = -1;
	int qPresentationIndex = -1;

	bool isValid() {
		return qGraphicsInedxs >= 0 && qPresentationIndex >= 0;
	}
};

struct SwapChainDetails {
	VkSurfaceCapabilitiesKHR surfaceCap;
	std::vector<VkSurfaceFormatKHR> surfaceForm;
	std::vector<VkPresentModeKHR> presentMode;
};

struct SwapChainImage {
	VkImage Image;
	VkImageView ImageView;
};

static std::vector<char> readFile(const std::string& filename) {
	std::ifstream file(filename, std::ios::binary | std::ios::ate);

	if (!file.is_open()) { std::cout << "\n Failed to open File \n"; }
	size_t fileSize = (size_t)file.tellg();
	std::vector<char> fileBuffer(fileSize);
	file.seekg(0);
	file.read(fileBuffer.data(), fileSize);
	file.close();
	return fileBuffer;
}

struct vertex {
	glm::vec3 pos;
	glm::vec3 col;
};


static uint32_t findMemType(VkPhysicalDevice physicalDevice , uint32_t allowedTypes, VkMemoryPropertyFlags flags)
{
	VkPhysicalDeviceMemoryProperties memprop;
	vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memprop);

	for (uint32_t i = 0; i < memprop.memoryTypeCount; i++) {
		if (allowedTypes & (1 << i) && (memprop.memoryTypes[i].propertyFlags & flags) == flags) {
			return i;
		}
	}
}


static void createBuffer(VkPhysicalDevice physicalDevice, VkDevice device, VkDeviceSize bufferSize, VkBufferUsageFlagBits bufferUsage, VkMemoryPropertyFlags bufferProp, VkBuffer* buffer, VkDeviceMemory *bufferMemory) {
	VkBufferCreateInfo bufferInfo{};
	bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	bufferInfo.size = bufferSize;
	bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
	bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	vkCreateBuffer(device, &bufferInfo, nullptr, buffer);

	VkMemoryRequirements memoryRequirement;
	vkGetBufferMemoryRequirements(device, *buffer, &memoryRequirement);

	VkMemoryAllocateInfo memoryAllocInfo{};
	memoryAllocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	memoryAllocInfo.allocationSize = memoryRequirement.size;
	memoryAllocInfo.memoryTypeIndex = findMemType(physicalDevice, memoryRequirement.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

	vkAllocateMemory(device, &memoryAllocInfo, nullptr, bufferMemory);
	vkBindBufferMemory(device, *buffer, *bufferMemory, 0);
}