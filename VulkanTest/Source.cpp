/*
* 1- initialize a glfw window and get infos from it
* 2- Get informationss for the application
* 3- Create infos for the instance
* 4- Get and Check support of Extentions for the Instance
* 5- Get the physical device
* 6- check family queues support
* 7- create logical device
* 8- create the surface
* 
* 
* Get rid of temperory and unuseful things
*/
#include "Mesh.h"

#include<iostream>
//#include<cstdlib>
#include<chrono>
#include<thread>
#include<vulkan/vulkan.h>
//#include<glm/vec4.hpp>
//#include<glm/mat4x4.hpp>
#include<glm/gtc/matrix_transform.hpp>


#include<GLFW/glfw3.h>


#include<vector>
#include<set>
#include<algorithm>
#include<array>

#include "Header.h"
#define GLFW_INCLUDE_VULKAN
//define GLFW_FORCE_RADIANCE
//#define GLFW_FORCE_DEPTH_ZERO_TO_ONE


struct mainDevice {
	VkPhysicalDevice phDvc;
	VkDevice lgcDvc;
}mainDevice;

struct MVP {
	glm::mat4 model;
	glm::mat4 view;
	glm::mat4 projection;

}mvp;


VkInstance instance;

VkQueue graphicsQueue;
VkQueue presentationQueue;
VkSurfaceKHR surface;
VkSwapchainKHR swapchain;
VkPipelineLayout pipelineLayout;

VkRenderPass renderpass;
VkPipeline pipeline;

VkFormat swapchainImageFormat;
VkExtent2D swapchainExtent;

std::vector<Mesh> myMesh;

VkDescriptorSetLayout dsLayout;

std::vector<VkBuffer>uniformBuffer;
std::vector<VkDeviceMemory>uniformBufferMemory;

VkDescriptorPool dsPool;
std::vector<VkDescriptorSet> descriptorSets;



std::vector<VkSemaphore> imageAvailable;
std::vector<VkSemaphore> renderFinished;
std::vector<VkFence> drawFences;

const int max_images = 2;
int current_frame = 0;

std::vector<SwapChainImage> swapchainImages;
std::vector<VkFramebuffer> swapchainFramebuffers;
std::vector<VkCommandBuffer> commandbuffers;

VkCommandPool graphicsCommandPool;

GLFWwindow* window;
QueFamilyIndices getQueFamilies(VkPhysicalDevice device);
SwapChainDetails getSwapchainDetails(VkPhysicalDevice device);
void getPhDvc();


bool checkDeviceExSupp(VkPhysicalDevice device) {
	uint32_t deviceExCount = 0;
	vkEnumerateDeviceExtensionProperties(device, nullptr, &deviceExCount, nullptr);

	if (deviceExCount == 0) {
		std::cout << "\nError , No Device Extension found\n";
		return false;
	}

	std::vector<VkExtensionProperties> props(deviceExCount);
	vkEnumerateDeviceExtensionProperties(device, nullptr, &deviceExCount, props.data());

	for (const auto& deviceEx : deviceExtensions) {
		bool hasEx = false;
		for (const auto& prop : props) {
			if (strcmp(prop.extensionName, deviceEx)) {
				std::cout << "\nThe Device Does Support Swapchain : " << prop.extensionName << '\n';
				hasEx = true;
				break;
			}
		}
		if (!hasEx) { return false; }
	}
	return true;
	
}


void createSurface() {
	VkResult result = glfwCreateWindowSurface(instance, window, nullptr, &surface);
	if (result != VK_SUCCESS) {
		std::cout << "\n Surface Error lol";
	}
}


void creatLgcDv() {

	QueFamilyIndices index = getQueFamilies(mainDevice.phDvc);
	
	std::vector<VkDeviceQueueCreateInfo> queueCreateeInfos;
	std::set<int> queueFamilyIndices = { index.qGraphicsInedxs, index.qPresentationIndex };

	for (const auto& queueFamilyIndex : queueFamilyIndices) {
		VkDeviceQueueCreateInfo q_create_info{};

		q_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		q_create_info.queueFamilyIndex = queueFamilyIndex;
		q_create_info.queueCount = 1;
		float priority = 1.0f;
		q_create_info.pQueuePriorities = &priority;

		queueCreateeInfos.push_back(q_create_info);
	}


	VkDeviceCreateInfo create_lgc_info{};
	create_lgc_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	create_lgc_info.queueCreateInfoCount =static_cast<uint32_t>(queueCreateeInfos.size());
	create_lgc_info.pQueueCreateInfos = queueCreateeInfos.data();
	create_lgc_info.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
	create_lgc_info.ppEnabledExtensionNames = deviceExtensions.data();

	VkPhysicalDeviceFeatures features = {};
	create_lgc_info.pEnabledFeatures = &features;

	VkResult result = vkCreateDevice(mainDevice.phDvc, &create_lgc_info, nullptr, &mainDevice.lgcDvc);
	if (result != VK_SUCCESS) { std::cout << "\nError Lgcl\n"; }

	vkGetDeviceQueue(mainDevice.lgcDvc, index.qGraphicsInedxs, 0, &graphicsQueue);
	vkGetDeviceQueue(mainDevice.lgcDvc, index.qPresentationIndex, 0, &presentationQueue);
	
}


QueFamilyIndices getQueFamilies(VkPhysicalDevice device) {
	QueFamilyIndices index;

	uint32_t queFcount = 0;
	vkGetPhysicalDeviceQueueFamilyProperties(device, &queFcount, nullptr);

	std::vector<VkQueueFamilyProperties> queueList(queFcount);
	vkGetPhysicalDeviceQueueFamilyProperties(device, &queFcount, queueList.data());
	int i = 0;
	for (const auto &queue : queueList) {
		if (queue.queueCount > 0 && queue.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
			index.qGraphicsInedxs = i;
		}

		VkBool32 presentationSupport = false;
		vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &presentationSupport);

		if (queue.queueCount > 0 && presentationSupport) { index.qPresentationIndex = i; }

		if (index.isValid()) { break; }
		i++;
	}
	return index;
}
uint32_t x = 0;
SwapChainDetails getSwapchainDetails(VkPhysicalDevice device) {
	SwapChainDetails swapchainDetails;
	vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &swapchainDetails.surfaceCap);

	uint32_t formatCount = 0;
	vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface,&formatCount , nullptr);
	x = formatCount;
	if(formatCount!=0){
		swapchainDetails.surfaceForm.resize(formatCount);
		vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, swapchainDetails.surfaceForm.data());
	}

	uint32_t presentationCount = 0;
	vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentationCount, nullptr);

	if(presentationCount != 0){
		swapchainDetails.presentMode.resize(presentationCount);
		vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentationCount, swapchainDetails.presentMode.data());
	}
	std::cout << "\ngetting Swapchain Details\n";
	return swapchainDetails;
}

VkSurfaceFormatKHR chooseBestFormat(const std::vector<VkSurfaceFormatKHR> &formats) {
	if (formats.size() == 1 && formats[0].format == VK_FORMAT_UNDEFINED) {
		return { VK_FORMAT_R8G8B8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR };
	}
	for (const auto &format : formats) {
		if ((format.format == VK_FORMAT_R8G8B8A8_UNORM || format.format == VK_FORMAT_B8G8R8A8_UNORM) &&
			(format.colorSpace == VK_COLORSPACE_SRGB_NONLINEAR_KHR)) {
			std::cout << "\n format found\n";
			return format;
		}
	}
	return formats[0];
}

VkPresentModeKHR chooseBestPresent(const std::vector<VkPresentModeKHR> presents) {
	for (const auto& present : presents) {
		if (present == VK_PRESENT_MODE_MAILBOX_KHR) {
			return present;
		}
	}
	return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities) {
	if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
		return capabilities.currentExtent;
	}
	else {
		int height, width;
		glfwGetFramebufferSize(window, &width, &height);

		VkExtent2D newExtent{};
		newExtent.height = static_cast<uint32_t>(height);
		newExtent.width = static_cast<uint32_t>(width);
	
		newExtent.width = std::max(capabilities.minImageExtent.width, std::min(capabilities.maxImageExtent.width, newExtent.width));
		newExtent.height = std::max(capabilities.minImageExtent.height, std::min(capabilities.maxImageExtent.height, newExtent.height));

		return newExtent;
	}
}

VkImageView imageView(VkImage image, VkFormat format, VkImageAspectFlags aspectFlags) {
	VkImageViewCreateInfo imageviewCreateInfo{};
	imageviewCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
	imageviewCreateInfo.format = format;
	imageviewCreateInfo.image = image;
	imageviewCreateInfo.flags = aspectFlags;
	imageviewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
	imageviewCreateInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
	imageviewCreateInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
	imageviewCreateInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
	imageviewCreateInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

	imageviewCreateInfo.subresourceRange.aspectMask = aspectFlags;
	imageviewCreateInfo.subresourceRange.baseMipLevel = 0;
	imageviewCreateInfo.subresourceRange.levelCount = 1;
	imageviewCreateInfo.subresourceRange.baseArrayLayer = 0;
	imageviewCreateInfo.subresourceRange.layerCount = 1;

	VkImageView imageView;
	VkResult result = vkCreateImageView(mainDevice.lgcDvc, &imageviewCreateInfo, nullptr, &imageView);

	if (result != VK_SUCCESS) { std::cout << "\nError when creating image view function\n"; }
	return imageView;
}


bool isSuitable(VkPhysicalDevice device) {
	QueFamilyIndices indices = getQueFamilies(device);
	bool ExSupport = checkDeviceExSupp(device);

	bool swapchainValid = false;
	if (ExSupport) {
		SwapChainDetails swapChainDetails = getSwapchainDetails(device);
		
		swapchainValid = !swapChainDetails.surfaceForm.empty() && !swapChainDetails.presentMode.empty();
		if (swapchainValid) {
			swapchainValid = true;
			std::cout << "\nSwap Chain is Valid\n";
		}
		else { std::cout << "\n Swapchain Not Valid\n"; }
	}
	return indices.isValid() && ExSupport && swapchainValid;
}


void getPhDvc() {
	uint32_t dcount = 0;
	vkEnumeratePhysicalDevices(instance, &dcount,nullptr);

	if (dcount == 0) {
		throw std::runtime_error("Can't find GPUs lol");
	}

	std::vector<VkPhysicalDevice> phDvcs(dcount);
	vkEnumeratePhysicalDevices(instance, &dcount, phDvcs.data());

	//mainDevice.phDvc = phDvcs[0];
	for (const auto& phDvc : phDvcs) {
		if (isSuitable(phDvc)) {
			mainDevice.phDvc = phDvc;
			
			std::cout << "Suitable Mate  ";
			break;
		}
	}
}


void diviceName() {
	VkPhysicalDevice device = mainDevice.phDvc;
	VkPhysicalDeviceProperties deviceProp;
	vkGetPhysicalDeviceProperties(device, &deviceProp);
	std::cout << deviceProp.deviceName;
}

bool checkExSupp(std::vector<const char*>*checkExs) {
	uint32_t exc = 0;
	vkEnumerateInstanceExtensionProperties(nullptr, &exc, nullptr);

	std::vector<VkExtensionProperties>extentions(exc);
	vkEnumerateInstanceExtensionProperties(nullptr, &exc, extentions.data());

	for (const auto  checkEx : *checkExs) {
		bool hasEx = false;
		for (const auto & ex : extentions) {
			if (strcmp(checkEx, ex.extensionName)) {
				hasEx = true;
				break;
			}
		}
		if (!hasEx) {
			return false;
		}
	}
	//std::cout << "Will be checked : " << ;
	return true;
}

void createInstance() {
	VkApplicationInfo app_info{};
	app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	app_info.apiVersion = VK_MAKE_VERSION(1, 0, 0);
	app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
	app_info.pApplicationName = "vULKAN tRIA";
	app_info.pEngineName = "No Engine";
	app_info.engineVersion = VK_MAKE_VERSION(1, 0, 0);

	uint32_t excount = 0;
	const char** glfwex;
	glfwex = glfwGetRequiredInstanceExtensions(&excount);

	std::vector<const char*> instExs;

	if (!checkExSupp(&instExs)) {
		std::cout << "hlllllooooooooolllllll\n";
	}

	VkInstanceCreateInfo instanceCreateInfo{};
	instanceCreateInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	instanceCreateInfo.pApplicationInfo = &app_info;
	instanceCreateInfo.enabledExtensionCount = excount;
	instanceCreateInfo.ppEnabledExtensionNames = glfwex;
	instanceCreateInfo.enabledLayerCount = 0;

	vkCreateInstance(&instanceCreateInfo, NULL, &instance);

}


void createSwapchain() {
	SwapChainDetails swapchainDetails = getSwapchainDetails(mainDevice.phDvc);

	VkSurfaceFormatKHR surfaceFormat = chooseBestFormat(swapchainDetails.surfaceForm);
	VkPresentModeKHR presentMode = chooseBestPresent(swapchainDetails.presentMode);
	VkExtent2D extent = chooseSwapExtent(swapchainDetails.surfaceCap);

	VkSwapchainCreateInfoKHR swapchainCreateInfo{};
	uint32_t imageCount = swapchainDetails.surfaceCap.minImageCount + 1;

	if (imageCount > swapchainDetails.surfaceCap.maxImageCount
		&& swapchainDetails.surfaceCap.maxImageCount > 0)
	{
		imageCount = swapchainDetails.surfaceCap.maxImageCount;
	}

	swapchainCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	swapchainCreateInfo.surface = surface;
	swapchainCreateInfo.imageFormat = surfaceFormat.format;
	swapchainCreateInfo.imageColorSpace = surfaceFormat.colorSpace;
	swapchainCreateInfo.imageExtent = extent;
	swapchainCreateInfo.presentMode = presentMode;
	swapchainCreateInfo.minImageCount = imageCount;
	swapchainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	swapchainCreateInfo.imageArrayLayers = 1;
	swapchainCreateInfo.preTransform = swapchainDetails.surfaceCap.currentTransform;
	swapchainCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	swapchainCreateInfo.clipped = VK_TRUE;
	std::cout <<"\n image count: "<< imageCount<<"\n";
	QueFamilyIndices index = getQueFamilies(mainDevice.phDvc);
	if (index.qGraphicsInedxs != index.qPresentationIndex) {
		uint32_t queueFamilyIndecis[] = { (uint32_t)index.qGraphicsInedxs , (uint32_t)index.qPresentationIndex };

		swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
		swapchainCreateInfo.queueFamilyIndexCount = 2;
		swapchainCreateInfo.pQueueFamilyIndices = queueFamilyIndecis;
	}
	else {
		swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		swapchainCreateInfo.queueFamilyIndexCount = 0;
		//swapchainCreateInfo.pQueueFamilyIndices = nullptr;
	}
	swapchainCreateInfo.oldSwapchain = VK_NULL_HANDLE;


	VkResult result = vkCreateSwapchainKHR(mainDevice.lgcDvc,&swapchainCreateInfo, nullptr,&swapchain);
	if (result != VK_SUCCESS) {
		std::cout << "\n Swapchain Havn't been created get dunked on pal\n";
	}

	swapchainImageFormat = surfaceFormat.format;
	swapchainExtent = extent;

	uint32_t swapchainImgeCount = 0;
	vkGetSwapchainImagesKHR(mainDevice.lgcDvc, swapchain, &swapchainImgeCount, nullptr);
	std::vector<VkImage> images(swapchainImgeCount);
	vkGetSwapchainImagesKHR(mainDevice.lgcDvc, swapchain, &swapchainImgeCount, images.data());

	for (VkImage image : images) {
		SwapChainImage swapchainImage = {};
		swapchainImage.Image = image;

		swapchainImage.ImageView = imageView(image, swapchainImageFormat, VK_IMAGE_ASPECT_COLOR_BIT);

		swapchainImages.push_back(swapchainImage);
	}
}


VkShaderModule createShaderModule(const std::vector<char>& code) {
	VkShaderModuleCreateInfo shaderModuleInfo{};
	shaderModuleInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	shaderModuleInfo.codeSize = code.size();
	shaderModuleInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

	VkShaderModule shaderModule;
	VkResult result = vkCreateShaderModule(mainDevice.lgcDvc, &shaderModuleInfo, nullptr, &shaderModule);
	if (result != VK_SUCCESS) { std::cout << "\nFailed to create Shader Module \n"; }
	return shaderModule;
}


void createRenderPass() {

	VkAttachmentDescription colorAttachment{};
	colorAttachment.format = swapchainImageFormat;
	colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
	colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
	
	VkAttachmentReference attchReference{};
	attchReference.attachment = 0;
	attchReference.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

	VkSubpassDescription subpassDescription{};
	subpassDescription.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpassDescription.colorAttachmentCount = 1;
	subpassDescription.pColorAttachments = &attchReference;
	
	std::array<VkSubpassDependency, 2> subpassDependencies;
	subpassDependencies[0].srcSubpass =		VK_SUBPASS_EXTERNAL;
	subpassDependencies[0].dstSubpass =		0;
	subpassDependencies[0].srcStageMask =	VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
	subpassDependencies[0].dstStageMask =	VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	subpassDependencies[0].srcAccessMask =	VK_ACCESS_MEMORY_READ_BIT;
	subpassDependencies[0].dstAccessMask =	VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
	subpassDependencies[0].dependencyFlags = 0;
	
	subpassDependencies[1].srcSubpass = 0;
	subpassDependencies[1].dstSubpass = VK_SUBPASS_EXTERNAL;
	subpassDependencies[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	subpassDependencies[1].dstStageMask = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
	subpassDependencies[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
	subpassDependencies[1].dstAccessMask = VK_ACCESS_MEMORY_READ_BIT;
	subpassDependencies[1].dependencyFlags = 0;


	VkRenderPassCreateInfo renderpassCreateInfo{};
	renderpassCreateInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
	renderpassCreateInfo.attachmentCount = 1;
	renderpassCreateInfo.pAttachments = &colorAttachment;
	renderpassCreateInfo.subpassCount = 1;
	renderpassCreateInfo.pSubpasses = &subpassDescription;
	renderpassCreateInfo.dependencyCount = static_cast<uint32_t>(subpassDependencies.size());
	renderpassCreateInfo.pDependencies = subpassDependencies.data();

	VkResult result = vkCreateRenderPass(mainDevice.lgcDvc, &renderpassCreateInfo, nullptr, &renderpass);
	if (result != VK_SUCCESS) { std::cout << "\n Failed To Create Render Pass\n"; }
}

void createGraphicsPipeline() {
	auto vertexShaderCode = readFile("Shaders/vert.spv");
	auto fragmentShaderCode = readFile("Shaders/frag.spv");
	VkShaderModule vertexShaderModule = createShaderModule(vertexShaderCode);
	VkShaderModule fragmentShaderModule = createShaderModule(fragmentShaderCode);

	VkPipelineShaderStageCreateInfo vertexShaderInfo{};
	vertexShaderInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	vertexShaderInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
	vertexShaderInfo.module = vertexShaderModule;
	vertexShaderInfo.pName = "main";

	VkPipelineShaderStageCreateInfo fragmentShaderInfo{};
	fragmentShaderInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	fragmentShaderInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	fragmentShaderInfo.module = fragmentShaderModule;
	fragmentShaderInfo.pName = "main";

	VkPipelineShaderStageCreateInfo shaderStages[] = { vertexShaderInfo, fragmentShaderInfo };

	VkVertexInputBindingDescription bindingDescription{};
	bindingDescription.binding = 0;
	bindingDescription.stride = sizeof(vertex);
	bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
	
	std::array< VkVertexInputAttributeDescription,2> attributeDescriptio;
	attributeDescriptio[0].binding = 0;
	attributeDescriptio[0].format = VK_FORMAT_R32G32B32_SFLOAT;
	attributeDescriptio[0].location = 0;
	attributeDescriptio[0].offset = offsetof(vertex, pos);

	attributeDescriptio[1].binding = 0;
	attributeDescriptio[1].format = VK_FORMAT_R32G32B32_SFLOAT;
	attributeDescriptio[1].location = 1;
	attributeDescriptio[1].offset = offsetof(vertex, col);
	
	VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
	vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
	vertexInputInfo.vertexBindingDescriptionCount = 1;
	vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;
	vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptio.size());
	vertexInputInfo.pVertexAttributeDescriptions = attributeDescriptio.data();

	VkPipelineInputAssemblyStateCreateInfo assemblyInputInfo{};
	assemblyInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	assemblyInputInfo.topology =  VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST	;
	assemblyInputInfo.primitiveRestartEnable = VK_FALSE;

	VkViewport viewPort{};
	viewPort.x = 0.0f;
	viewPort.y = 0.0f;
	viewPort.width = (float)swapchainExtent.width;
	viewPort.height = (float)swapchainExtent.height;
	viewPort.minDepth = 0.0f;
	viewPort.maxDepth = 1.0f;

	VkRect2D scissor{};
	scissor.offset = { 0,0 };
	scissor.extent = swapchainExtent;

	VkPipelineViewportStateCreateInfo viewportInfo{};
	viewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewportInfo.viewportCount = 1;
	viewportInfo.pViewports = &viewPort;
	viewportInfo.scissorCount = 1;
	viewportInfo.pScissors = &scissor;

	std::vector<VkDynamicState> dynamicStatesEnables;
	dynamicStatesEnables.push_back(VK_DYNAMIC_STATE_VIEWPORT);
	dynamicStatesEnables.push_back(VK_DYNAMIC_STATE_SCISSOR);

	VkPipelineDynamicStateCreateInfo dynamicStateInfo{};
	dynamicStateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	dynamicStateInfo.dynamicStateCount = static_cast<uint32_t>(dynamicStatesEnables.size());
	dynamicStateInfo.pDynamicStates = dynamicStatesEnables.data();

	VkPipelineRasterizationStateCreateInfo rasterizationCreatInfo{};
	rasterizationCreatInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	rasterizationCreatInfo.depthClampEnable = VK_FALSE;
	rasterizationCreatInfo.rasterizerDiscardEnable = VK_FALSE;
	rasterizationCreatInfo.polygonMode = VK_POLYGON_MODE_FILL;
	rasterizationCreatInfo.lineWidth = 1.0f;
	rasterizationCreatInfo.cullMode = VK_CULL_MODE_FRONT_BIT;
	rasterizationCreatInfo.frontFace = VK_FRONT_FACE_CLOCKWISE;
	rasterizationCreatInfo.depthBiasEnable = VK_FALSE;

	VkPipelineMultisampleStateCreateInfo multisamolingCreateInfo{};
	multisamolingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	multisamolingCreateInfo.rasterizationSamples = VK_SAMPLE_COUNT_4_BIT;
	multisamolingCreateInfo.sampleShadingEnable = VK_FALSE;

	VkPipelineColorBlendAttachmentState colorBlendAttach{};
	colorBlendAttach.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
	colorBlendAttach.blendEnable = VK_TRUE;
	colorBlendAttach.srcColorBlendFactor = VK_BLEND_FACTOR_DST_ALPHA;
	colorBlendAttach.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
	colorBlendAttach.colorBlendOp = VK_BLEND_OP_ADD;
	colorBlendAttach.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
	colorBlendAttach.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
	colorBlendAttach.alphaBlendOp = VK_BLEND_OP_ADD;

	VkPipelineColorBlendStateCreateInfo colorBlendCreateInfo{};
	colorBlendCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	colorBlendCreateInfo.logicOpEnable = VK_FALSE;
	//colorBlendCreateInfo.logicOp = VK_LOGIC_OP_COPY;
	colorBlendCreateInfo.attachmentCount = 1;
	colorBlendCreateInfo.pAttachments = &colorBlendAttach;



	VkPipelineLayoutCreateInfo layoutCreateInfo{};
	layoutCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	layoutCreateInfo.setLayoutCount = 1;
	layoutCreateInfo.pSetLayouts = &dsLayout;
	layoutCreateInfo.pushConstantRangeCount = 0;
	layoutCreateInfo.pPushConstantRanges = nullptr;
	
	

	VkResult result = vkCreatePipelineLayout(mainDevice.lgcDvc, &layoutCreateInfo, nullptr, &pipelineLayout);
	if (result != VK_SUCCESS) { std::cout << "\n Failed to create Pipeline Layout \n"; }

	VkGraphicsPipelineCreateInfo pipelineInfo{};
	pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	pipelineInfo.layout = pipelineLayout;
	pipelineInfo.pColorBlendState = &colorBlendCreateInfo;
	pipelineInfo.pRasterizationState = &rasterizationCreatInfo;
	pipelineInfo.pInputAssemblyState = &assemblyInputInfo;
	pipelineInfo.pMultisampleState = &multisamolingCreateInfo;
	pipelineInfo.pVertexInputState = &vertexInputInfo;
	pipelineInfo.pViewportState = &viewportInfo;
	pipelineInfo.renderPass = renderpass;
	pipelineInfo.stageCount = 2;
	pipelineInfo.pStages = shaderStages;
	pipelineInfo.pDepthStencilState = nullptr;
	pipelineInfo.pDynamicState = nullptr;
	pipelineInfo.subpass = 0;

	pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;
	pipelineInfo.basePipelineIndex = -1;


	VkResult result2 = vkCreateGraphicsPipelines(mainDevice.lgcDvc, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);

	if (result2 != VK_SUCCESS) { std::cout << "\nFailed To Create A Pipeline\n"; }

	vkDestroyShaderModule(mainDevice.lgcDvc, vertexShaderModule, nullptr);
	vkDestroyShaderModule(mainDevice.lgcDvc, fragmentShaderModule, nullptr);

}




void createFramebuffers() {
	swapchainFramebuffers.resize(swapchainImages.size());

	for (size_t i = 0; i < swapchainFramebuffers.size(); i++) {
		
			std::array<VkImageView, 1> framebufferImageViews{
				swapchainImages[i].ImageView
			};

			VkFramebufferCreateInfo framebufferCreateInfo{};
			framebufferCreateInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
			framebufferCreateInfo.renderPass = renderpass;
			framebufferCreateInfo.attachmentCount = 1;
			framebufferCreateInfo.pAttachments = framebufferImageViews.data();
			framebufferCreateInfo.width = swapchainExtent.width;
			framebufferCreateInfo.height = swapchainExtent.height;
			framebufferCreateInfo.layers = 1;

			VkResult result = vkCreateFramebuffer(mainDevice.lgcDvc, &framebufferCreateInfo, nullptr, &swapchainFramebuffers[i]);
			if (result != VK_SUCCESS) { std::cout << "\nFailed To Create Framebuffer!\n"; }
	}
}

void createCommandPool() {

	QueFamilyIndices index = getQueFamilies(mainDevice.phDvc);
	
	VkCommandPoolCreateInfo commandpoolCreateInfo{};
	commandpoolCreateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	commandpoolCreateInfo.queueFamilyIndex = index.qGraphicsInedxs;

	VkResult result = vkCreateCommandPool(mainDevice.lgcDvc, &commandpoolCreateInfo, nullptr, &graphicsCommandPool);
	if (result != VK_SUCCESS) { std::cout << "\nFailed to create Command Pool\n"; }

}

void createCommandBuffer() {
	commandbuffers.resize(swapchainFramebuffers.size());
	VkCommandBufferAllocateInfo commandBufferAllocInfo{};
	commandBufferAllocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	commandBufferAllocInfo.commandPool = graphicsCommandPool;
	commandBufferAllocInfo.commandBufferCount = static_cast<uint32_t>(commandbuffers.size());
	commandBufferAllocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

	VkResult result = vkAllocateCommandBuffers(mainDevice.lgcDvc, &commandBufferAllocInfo, commandbuffers.data());
	if (result != VK_SUCCESS) {
		std::cout << "\nFailed To Allocate Command Buffer\n";
	}
}

void createUniformBuffer() {
	VkDeviceSize bufferSize = sizeof(MVP);
	uniformBuffer.resize(swapchainImages.size());
	uniformBufferMemory.resize(swapchainImages.size());
	for(size_t i = 0; i<uniformBuffer.size(); i++){
		createBuffer(mainDevice.phDvc, mainDevice.lgcDvc, bufferSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, &uniformBuffer[i], &uniformBufferMemory[i]);
	}
}

void createDescritorLayout() {

	VkDescriptorSetLayoutBinding dsLayoutBinding{};
	dsLayoutBinding.binding = 0;
	dsLayoutBinding.descriptorCount = 1;
	dsLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	dsLayoutBinding.pImmutableSamplers = nullptr;
	dsLayoutBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;

	VkDescriptorSetLayoutCreateInfo dsCreateInfo{};
	dsCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	dsCreateInfo.bindingCount = 1;
	dsCreateInfo.pBindings = &dsLayoutBinding;
	
	vkCreateDescriptorSetLayout(mainDevice.lgcDvc, &dsCreateInfo, nullptr, &dsLayout);
}

void createDescriptorPool() {
	VkDescriptorPoolSize poolSize{};
	poolSize.descriptorCount = static_cast<uint32_t>(uniformBuffer.size());
	poolSize.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

	VkDescriptorPoolCreateInfo dsPoolCreateInfo{};
	dsPoolCreateInfo.maxSets = static_cast<uint32_t>(uniformBuffer.size());
	dsPoolCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	dsPoolCreateInfo.poolSizeCount = 1;
	dsPoolCreateInfo.pPoolSizes = &poolSize;
	 
	vkCreateDescriptorPool(mainDevice.lgcDvc, &dsPoolCreateInfo, nullptr, &dsPool);

}

void createDescriptorSet() {
	descriptorSets.resize(uniformBuffer.size());
	std::vector<VkDescriptorSetLayout>layouts(uniformBuffer.size(), dsLayout);
	VkDescriptorSetAllocateInfo dsAllocInfo{};
	dsAllocInfo.descriptorSetCount = static_cast<uint32_t>(uniformBuffer.size());
	dsAllocInfo.descriptorPool = dsPool;
	dsAllocInfo.pSetLayouts = layouts.data();
	dsAllocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	
	vkAllocateDescriptorSets(mainDevice.lgcDvc, &dsAllocInfo, descriptorSets.data());
		
	for (size_t i = 0; i < uniformBuffer.size(); i++) {
		VkDescriptorBufferInfo mvpBufferInfo{};
		mvpBufferInfo.buffer = uniformBuffer[i];
		mvpBufferInfo.offset = 0;
		mvpBufferInfo.range = sizeof(MVP);

		VkWriteDescriptorSet mvpSetWrite{};
		mvpSetWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		mvpSetWrite.dstSet = descriptorSets[i];
		mvpSetWrite.descriptorCount = 1;
		mvpSetWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		mvpSetWrite.dstBinding = 0;
		mvpSetWrite.dstArrayElement = 0;
		mvpSetWrite.pBufferInfo = &mvpBufferInfo;

		vkUpdateDescriptorSets(mainDevice.lgcDvc, 1, &mvpSetWrite, 0, nullptr);
	}
}

void updateUniformBuffer(uint32_t imageIndex) {
	void* data;
	vkMapMemory(mainDevice.lgcDvc, uniformBufferMemory[imageIndex], 0, sizeof(MVP), 0, &data);
	memcpy(data, &mvp, sizeof(MVP));
	vkUnmapMemory(mainDevice.lgcDvc, uniformBufferMemory[imageIndex]);
}

void recordCommand() {
	VkCommandBufferBeginInfo cmdBfrBeginInfo{};
	cmdBfrBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	//	cmdBfrBeginInfo.flags = VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT;

	VkRenderPassBeginInfo renderpassBeginInfo{};
	renderpassBeginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	renderpassBeginInfo.renderPass = renderpass;
	renderpassBeginInfo.renderArea.offset = { 0, 0 };
	renderpassBeginInfo.renderArea.extent = swapchainExtent;
	VkClearValue clearValue[] = { {0.2f, 0.2f, 0.2f, 1.0f},{1.0f, 1.0f, 1.0f, 1.0f} };
	renderpassBeginInfo.pClearValues = clearValue;
	renderpassBeginInfo.clearValueCount = 1;

	for (size_t i = 0; i < commandbuffers.size(); i++) {
		renderpassBeginInfo.framebuffer = swapchainFramebuffers[i];

		vkBeginCommandBuffer(commandbuffers[i], &cmdBfrBeginInfo);
		vkCmdBeginRenderPass(commandbuffers[i], &renderpassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);
		vkCmdBindPipeline(commandbuffers[i], VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
		for(int j = 0;j < myMesh.size(); j++){
			VkBuffer vertexBuffers[] = { myMesh[j].getVertexBuffer()};
			VkDeviceSize offsets[] = { 0 };
			vkCmdBindVertexBuffers(commandbuffers[i], 0, 1, vertexBuffers, offsets);
			vkCmdBindIndexBuffer(commandbuffers[i], myMesh[j].getIndexBuffer(), 0, VK_INDEX_TYPE_UINT32);
			vkCmdBindDescriptorSets(commandbuffers[i], VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &descriptorSets[i], 0, nullptr);
			vkCmdDrawIndexed(commandbuffers[i], myMesh[j].getindicesCount(), 1, 0, 0, 0);
		}
		vkCmdEndRenderPass(commandbuffers[i]);
		vkEndCommandBuffer(commandbuffers[i]);
	}
}

void createSyncronization() {
	imageAvailable.resize(max_images);
	renderFinished.resize(max_images);
	drawFences.resize(max_images);



	VkSemaphoreCreateInfo semaphoreCreateInfo{};
	semaphoreCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
	
	VkFenceCreateInfo fenceInfo{};
	fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
	fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

	for(int i = 0; i<max_images;i++){
		if (vkCreateSemaphore(mainDevice.lgcDvc, &semaphoreCreateInfo, nullptr, &imageAvailable[i]) != VK_SUCCESS ||
			vkCreateSemaphore(mainDevice.lgcDvc, &semaphoreCreateInfo, nullptr, &renderFinished[i]) != VK_SUCCESS ||
			vkCreateFence(mainDevice.lgcDvc, &fenceInfo, nullptr, &drawFences[i]) != VK_SUCCESS)
		{
			std::cout << "\nFailed To Create A Semaphore\n";
		}
	}
}

void draw() {
	uint32_t imageIndex;

	vkWaitForFences(mainDevice.lgcDvc, 1, &drawFences[current_frame], VK_FALSE, INT_MAX);

	vkResetFences(mainDevice.lgcDvc, 1, &drawFences[current_frame]);

	vkAcquireNextImageKHR(mainDevice.lgcDvc, swapchain, INT_MAX, imageAvailable[current_frame], drawFences[current_frame], &imageIndex);

	updateUniformBuffer(imageIndex);

	VkSubmitInfo submitInfo{};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.waitSemaphoreCount = 1;
	submitInfo.pWaitSemaphores = &imageAvailable[current_frame];
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &commandbuffers[imageIndex];
	VkPipelineStageFlags waitStages[] = {
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
	};
	submitInfo.pWaitDstStageMask = waitStages;
	submitInfo.signalSemaphoreCount = 1;
	submitInfo.pSignalSemaphores = &renderFinished[current_frame];

	VkResult result = vkQueueSubmit(graphicsQueue, 1, &submitInfo, drawFences[current_frame]);

	if (result != VK_SUCCESS) { std::cout << "\nFailed To Submet To Queue"; }

	VkPresentInfoKHR presentInfo{};
	presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	presentInfo.swapchainCount = 1;
	presentInfo.pSwapchains = &swapchain;
	presentInfo.waitSemaphoreCount = 1;
	presentInfo.pWaitSemaphores = &renderFinished[current_frame];
	presentInfo.pImageIndices = &imageIndex;

	result = vkQueuePresentKHR(graphicsQueue, &presentInfo);
	if (result != VK_SUCCESS) { std::cout << "\nFailed To Present Queue"; }

	current_frame = (current_frame + 1) % max_images;
}
void updateModel(glm::mat4 newModel) {
	mvp.model = newModel;
}


int main() {


	glfwInit();

	glfwWindowHint(GLFW_CLIENT_API, false);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
	GLFWmonitor* monitor = NULL;
	window = glfwCreateWindow(800, 600, "Hello Triangle", monitor, NULL);

	int i = 3;  
	std::cout << (i<<2);
	
	createInstance();

	createSurface();

	getPhDvc();
	
	creatLgcDv();

	

	createSwapchain();

	createRenderPass();
	createDescritorLayout();
	createGraphicsPipeline();
	
	createFramebuffers();
	createCommandPool();

	mvp.projection = glm::perspective(glm::radians(45.0f), (float)swapchainExtent.width / (float)swapchainExtent.height, 0.1f, 100.0f);
	mvp.view = glm::lookAt(glm::vec3(0.0f, 0.0f, 4.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(1.0f, 1.0f, 0.0f));
	//mvp.model = glm::mat4(0.0f);

	mvp.projection[1][1] *= -1;

	std::vector<vertex>vertices = {
		{{0.4,-0.4,0.0},{0.2,0.5,0.9}},
		{{0.4,0.4,0.0},{0.8,0.2,0.1}},
		{{-0.4, 0.4,0.0},{0.9,0.5,0.9}}, 

		{{-0.4,-0.4,0.0},{0.6,0.9,0.1}}
	};
	std::vector<vertex>vertices2 = {
		{{0.4+0.5,-0.4 + 0.5,0.0},{0.6,0.5,0.9}},
		{{0.4 + 0.5,0.4 + 0.5,0.0},{0.8,0.5,0.4}},
		{{-0.4 + 0.5, 0.4 + 0.5,0.0},{0.2,0.5,0.7}},

		{{-0.4 + 0.5,-0.4 + 0.5,0.0},{0.6,0.9,0.1}}
	};

	std::vector<vertex>vertices3 = {
			{ { -0.4, 0.4, 0.4 },{ 1.0f, 0.0f, 0.0f } } ,	// 0
			{ { -0.4, -0.4, 0.4 },{ 0.0f, 1.0f, 0.0f } } ,	    // 1
			{ { 0.4, -0.4, 0.4 },{ 0.0f, 0.0f, 1.0f } },    // 2
			{ { 0.4, 0.4, 0.4 },{ 1.0f, 1.0f, 0.0f } },  		
			{ { -0.4, 0.4, -0.4 },{ 1.0f, 0.0f, 0.0f } },	// 0
			{ { -0.4, -0.4, -0.4 },{ 0.0f, 1.0f, 0.0f } },	    // 1
			{ { 0.4, -0.4, -0.4 },{ 0.0f, 0.0f, 1.0f } },    // 2
			{ { 0.4, 0.4, -0.4 },{ 1.0f, 1.0f, 0.0f } }
	};

	std::vector<uint32_t>indices{
		0,1,2,2,3,0
	}; 
	std::vector<uint32_t>indices2{
		0,1,2,2,3,0,0,3,7,7,4,0,0,4,5,5,1,0,5,4,7,7,6,5,7,3,2,2,6,7,1,5,6,6,2,1
	};
	//Mesh m1 = Mesh(mainDevice.phDvc, mainDevice.lgcDvc, graphicsQueue, graphicsCommandPool, &vertices,&indices );
//	Mesh m2 = Mesh(mainDevice.phDvc, mainDevice.lgcDvc, graphicsQueue, graphicsCommandPool, &vertices2, &indices);
	Mesh m3 = Mesh(mainDevice.phDvc, mainDevice.lgcDvc, graphicsQueue, graphicsCommandPool, &vertices3, &indices2);

	//myMesh.push_back(m1);
	//myMesh.push_back(m2);
	myMesh.push_back(m3);


	createCommandBuffer();
	createUniformBuffer();
	createDescriptorPool();
	createDescriptorSet();
	recordCommand();
	createSyncronization();
	
	float angle = 0; 
	float deltaTime = 0.0f;
	float lastTime = 0.0f;

	while (!glfwWindowShouldClose(window)) {

		glfwPollEvents();

		float now = glfwGetTime();
		deltaTime = now - lastTime;
		lastTime = now;
		angle += 100.0f * deltaTime;
		if (angle > 360.0f) { angle -= 360.0f; }
		updateModel(glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(1.0f, 1.0f, 1.0f)));
		draw();

		//std::this_thread::sleep_for(std::chrono::milliseconds(1000));
	}

	vkDestroyDescriptorPool(mainDevice.lgcDvc, dsPool, nullptr);

	vkDeviceWaitIdle(mainDevice.lgcDvc);
	for(int i =0;i<myMesh.size();i++){
	myMesh[i].destroyBuffer();
	}
	for (int i = 0; i < max_images; i++) {
		vkDestroySemaphore(mainDevice.lgcDvc, renderFinished[i], nullptr);
		vkDestroySemaphore(mainDevice.lgcDvc, imageAvailable[i], nullptr);
		vkDestroyFence(mainDevice.lgcDvc, drawFences[i], nullptr);
		}
	vkDestroyCommandPool(mainDevice.lgcDvc, graphicsCommandPool, nullptr);
	for(auto &swapchainFramebuffer : swapchainFramebuffers){ 
		vkDestroyFramebuffer(mainDevice.lgcDvc, swapchainFramebuffer, nullptr);
	}
	vkDestroyDescriptorSetLayout(mainDevice.lgcDvc, dsLayout, nullptr);

	vkDestroyPipeline(mainDevice.lgcDvc, pipeline, nullptr);
	vkDestroyPipelineLayout(mainDevice.lgcDvc, pipelineLayout, nullptr);
	vkDestroyRenderPass(mainDevice.lgcDvc, renderpass, nullptr);

	for (auto image : swapchainImages) {
		vkDestroyImageView(mainDevice.lgcDvc, image.ImageView, nullptr);
	}
	vkDestroySwapchainKHR(mainDevice.lgcDvc, swapchain, nullptr);
	vkDestroySurfaceKHR(instance, surface, nullptr);
	vkDestroyInstance(instance, nullptr);
	glfwDestroyWindow(window);
	glfwTerminate();
	

}


/*for (size_t i = 0; i < excount; i++) {
			instExs.push_back(glfwex[i]);
	}
	for(auto &ex : instExs)
		std::cout << ex;*/


//std::cout << excount << '\t' << exs[0].extensionName;


/*VkSwapchainCreateInfoKHR create_swap{};
create_swap.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
create_swap.minImageCount = 4;
create_swap.imageFormat = VK_FORMAT_R8G8B8A8_SRGB;
create_swap.imageColorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR;
create_swap.imageExtent = VkExtent2D{1280, 720};
create_swap.imageArrayLayers = 1;
create_swap.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
create_swap.presentMode = VK_PRESENT_MODE_IMMEDIATE_KHR;*/

//vkCreateSwapchainKHR(, &create_swap, NULL, NULL);