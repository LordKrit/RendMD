// see tr_film_rays.h
#include "tr_film_rays.h"
#define VK_NO_PROTOTYPES
#include "vulkan/vulkan_core.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#include "rt/film_rays_spv.h"

#define VK_FUNCS(X) X(DestroyInstance) X(EnumeratePhysicalDevices) X(GetPhysicalDeviceProperties) X(GetPhysicalDeviceProperties2) X(GetPhysicalDeviceFeatures2) X(GetPhysicalDeviceMemoryProperties) X(GetPhysicalDeviceQueueFamilyProperties) X(EnumerateDeviceExtensionProperties) \
	X(CreateDevice) X(DestroyDevice) X(DeviceWaitIdle) X(GetDeviceQueue) X(CreateBuffer) X(DestroyBuffer) X(GetBufferMemoryRequirements) X(AllocateMemory) X(FreeMemory) X(BindBufferMemory) X(MapMemory) X(GetBufferDeviceAddress) \
	X(CreateImage) X(DestroyImage) X(GetImageMemoryRequirements) X(BindImageMemory) X(CreateImageView) X(DestroyImageView) X(CreateSampler) X(DestroySampler) X(CreateShaderModule) X(DestroyShaderModule) X(CreateDescriptorSetLayout) X(DestroyDescriptorSetLayout) \
	X(CreatePipelineLayout) X(DestroyPipelineLayout) X(CreateComputePipelines) X(DestroyPipeline) X(CreateDescriptorPool) X(DestroyDescriptorPool) X(AllocateDescriptorSets) X(UpdateDescriptorSets) X(CreateCommandPool) X(DestroyCommandPool) X(AllocateCommandBuffers) \
	X(BeginCommandBuffer) X(EndCommandBuffer) X(ResetCommandBuffer) X(QueueSubmit) X(CreateFence) X(DestroyFence) X(WaitForFences) X(ResetFences) X(CmdPipelineBarrier) X(CmdCopyBufferToImage) X(CmdCopyBuffer) X(CmdBindPipeline) X(CmdBindDescriptorSets) X(CmdDispatchBase) \
	X(CreateAccelerationStructureKHR) X(DestroyAccelerationStructureKHR) X(GetAccelerationStructureBuildSizesKHR) X(CmdBuildAccelerationStructuresKHR) X(GetAccelerationStructureDeviceAddressKHR)
#define X(n) static PFN_vk##n n##_;
VK_FUNCS(X)
#undef X

struct buf_t { VkBuffer b; VkDeviceMemory m; VkDeviceSize size; void* map; VkDeviceAddress at; };
struct accel_t { VkAccelerationStructureKHR as; buf_t store, scratch; VkDeviceAddress at; };
static struct
{
	void* lib; VkInstance inst; VkPhysicalDevice gpu; VkDevice dev; VkQueue queue; uint32_t family, align; VkPhysicalDeviceMemoryProperties mem;
	VkCommandPool pool; VkCommandBuffer cmd; VkFence fence; VkDescriptorSetLayout setLayout; VkPipelineLayout layout; VkPipeline pipe; VkDescriptorPool descPool; VkDescriptorSet set; VkSampler sampler;
	buf_t worldPos, worldTri, dynPos, dynTri, params, in, out, inst0; accel_t fix, dyn, top; int worldTris, dynTris; VkImage pics; VkDeviceMemory picsMem; VkImageView picsView; bool ready, dirty;
} v;

static bool Load(void* (*get)(const char*))
{
#define X(n) n##_ = reinterpret_cast<PFN_vk##n>(get("vk" #n)); if (!n##_) return false;
	VK_FUNCS(X)
#undef X
	return true;
}
static PFN_vkGetInstanceProcAddr s_get;
static uint32_t MemType(const uint32_t bits, const VkMemoryPropertyFlags want, const VkMemoryPropertyFlags nice)
{
	for (int pass = 0; pass < 2; pass++) for (uint32_t i = 0; i < v.mem.memoryTypeCount; i++) { const VkMemoryPropertyFlags f = v.mem.memoryTypes[i].propertyFlags, w = pass ? want : want | nice; if (bits & 1u << i && (f & w) == w) return i; }
	return ~0u;
}
static void Drop(buf_t& b) { if (b.b) DestroyBuffer_(v.dev, b.b, nullptr); if (b.m) FreeMemory_(v.dev, b.m, nullptr); b = {}; }
static bool Make(buf_t& b, const VkDeviceSize size, const VkBufferUsageFlags use, const bool host, const bool readBack = false)
{
	if (b.b && b.size >= size) return true;
	Drop(b); v.dirty = true;
	VkBufferCreateInfo c = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; c.size = size + size / 4 + 256; c.usage = use | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT; b.size = c.size;
	if (CreateBuffer_(v.dev, &c, nullptr, &b.b)) return false;
	VkMemoryRequirements r; GetBufferMemoryRequirements_(v.dev, b.b, &r);
	VkMemoryAllocateFlagsInfo fl = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO }; fl.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
	VkMemoryAllocateInfo a = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &fl }; a.allocationSize = r.size;
	a.memoryTypeIndex = host ? MemType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, readBack ? VK_MEMORY_PROPERTY_HOST_CACHED_BIT : 0) : MemType(r.memoryTypeBits, 0, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
	if (a.memoryTypeIndex == ~0u || AllocateMemory_(v.dev, &a, nullptr, &b.m) || BindBufferMemory_(v.dev, b.b, b.m, 0)) { Drop(b); return false; }
	if (host && MapMemory_(v.dev, b.m, 0, VK_WHOLE_SIZE, 0, &b.map)) { Drop(b); return false; }
	VkBufferDeviceAddressInfo d = { VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO }; d.buffer = b.b; b.at = GetBufferDeviceAddress_(v.dev, &d); return true;
}
static bool Begin() { ResetCommandBuffer_(v.cmd, 0); VkCommandBufferBeginInfo b = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; b.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; return !BeginCommandBuffer_(v.cmd, &b); }
static bool Finish()
{
	if (EndCommandBuffer_(v.cmd)) return false;
	VkSubmitInfo s = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; s.commandBufferCount = 1; s.pCommandBuffers = &v.cmd; ResetFences_(v.dev, 1, &v.fence);
	return !QueueSubmit_(v.queue, 1, &s, v.fence) && !WaitForFences_(v.dev, 1, &v.fence, VK_TRUE, 30000000000ull);
}
static void Barrier(const VkPipelineStageFlags a, const VkPipelineStageFlags b, const VkAccessFlags from, const VkAccessFlags to) { VkMemoryBarrier m = { VK_STRUCTURE_TYPE_MEMORY_BARRIER }; m.srcAccessMask = from; m.dstAccessMask = to; CmdPipelineBarrier_(v.cmd, a, b, 0, 1, &m, 0, nullptr, 0, nullptr); }
static void Drop(accel_t& a) { if (a.as) DestroyAccelerationStructureKHR_(v.dev, a.as, nullptr); Drop(a.store); Drop(a.scratch); a = {}; }
// records the build. count: triangles at pos, or instances at pos
static bool Build(accel_t& a, const VkDeviceAddress pos, const uint32_t count, const bool instances, const bool fast)
{
	VkAccelerationStructureGeometryKHR g = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR }; g.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
	if (instances) { g.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR; g.geometry.instances = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR }; g.geometry.instances.data.deviceAddress = pos; }
	else { auto& t = g.geometry.triangles; g.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR; t = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR }; t.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT; t.vertexData.deviceAddress = pos; t.vertexStride = 12; t.maxVertex = count * 3 - 1; t.indexType = VK_INDEX_TYPE_NONE_KHR; }
	VkAccelerationStructureBuildGeometryInfoKHR b = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR }; b.type = instances ? VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR : VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
	b.flags = fast ? VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR : VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR; b.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR; b.geometryCount = 1; b.pGeometries = &g;
	VkAccelerationStructureBuildSizesInfoKHR s = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR }; GetAccelerationStructureBuildSizesKHR_(v.dev, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &b, &count, &s);
	if (!a.as || a.store.size < s.accelerationStructureSize)
	{
		if (a.as) { DestroyAccelerationStructureKHR_(v.dev, a.as, nullptr); a.as = VK_NULL_HANDLE; }
		if (!Make(a.store, s.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, false)) return false;
		VkAccelerationStructureCreateInfoKHR c = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR }; c.buffer = a.store.b; c.size = a.store.size / 256 * 256; c.type = b.type; if (CreateAccelerationStructureKHR_(v.dev, &c, nullptr, &a.as)) return false;
		VkAccelerationStructureDeviceAddressInfoKHR d = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR }; d.accelerationStructure = a.as; a.at = GetAccelerationStructureDeviceAddressKHR_(v.dev, &d); v.dirty = true;
	}
	if (!Make(a.scratch, s.buildScratchSize + v.align, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false)) return false;
	b.dstAccelerationStructure = a.as; b.scratchData.deviceAddress = (a.scratch.at + v.align - 1) / v.align * v.align;
	VkAccelerationStructureBuildRangeInfoKHR r = { count, 0, 0, 0 }; const VkAccelerationStructureBuildRangeInfoKHR* pr = &r; CmdBuildAccelerationStructuresKHR_(v.cmd, 1, &b, &pr); return true;
}

bool RAY_Ready() { return v.ready; }
void RAY_Shutdown()
{
	if (v.dev)
	{
		DeviceWaitIdle_(v.dev);
		for (accel_t* a : { &v.fix, &v.dyn, &v.top }) Drop(*a);
		for (buf_t* b : { &v.worldPos, &v.worldTri, &v.dynPos, &v.dynTri, &v.params, &v.in, &v.out, &v.inst0 }) Drop(*b);
		if (v.picsView) DestroyImageView_(v.dev, v.picsView, nullptr); if (v.pics) DestroyImage_(v.dev, v.pics, nullptr); if (v.picsMem) FreeMemory_(v.dev, v.picsMem, nullptr);
		if (v.sampler) DestroySampler_(v.dev, v.sampler, nullptr); if (v.descPool) DestroyDescriptorPool_(v.dev, v.descPool, nullptr); if (v.pipe) DestroyPipeline_(v.dev, v.pipe, nullptr); if (v.layout) DestroyPipelineLayout_(v.dev, v.layout, nullptr);
		if (v.setLayout) DestroyDescriptorSetLayout_(v.dev, v.setLayout, nullptr); if (v.fence) DestroyFence_(v.dev, v.fence, nullptr); if (v.pool) DestroyCommandPool_(v.dev, v.pool, nullptr); DestroyDevice_(v.dev, nullptr);
	}
	if (v.inst && DestroyInstance_) DestroyInstance_(v.inst, nullptr);
	void* const lib = v.lib; v = {}; v.lib = lib;	// the driver's library stays
}
bool RAY_Init(char* say, const size_t max)
{
	if (v.ready) return true;
	const auto no = [&](const char* why) { snprintf(say, max, "%s", why); RAY_Shutdown(); return false; };
	if (!v.lib)
	{
#ifdef _WIN32
		v.lib = reinterpret_cast<void*>(LoadLibraryA("vulkan-1.dll")); if (v.lib) s_get = reinterpret_cast<PFN_vkGetInstanceProcAddr>(reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(v.lib), "vkGetInstanceProcAddr")));
#else
		v.lib = dlopen("libvulkan.so.1", RTLD_NOW); if (v.lib) s_get = reinterpret_cast<PFN_vkGetInstanceProcAddr>(dlsym(v.lib, "vkGetInstanceProcAddr"));
#endif
	}
	if (!v.lib || !s_get) return no("no Vulkan driver");
	const auto create = reinterpret_cast<PFN_vkCreateInstance>(s_get(nullptr, "vkCreateInstance")); if (!create) return no("no Vulkan driver");
	VkApplicationInfo app = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; app.apiVersion = VK_API_VERSION_1_2; VkInstanceCreateInfo ic = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ic.pApplicationInfo = &app;
	if (create(&ic, nullptr, &v.inst)) return no("Vulkan 1.2 refused");
	if (!Load([](const char* n) { return reinterpret_cast<void*>(s_get(v.inst, n)); })) return no("the Vulkan driver knows no ray tracing");
	VkPhysicalDevice gpus[8]; uint32_t n = 8; EnumeratePhysicalDevices_(v.inst, &n, gpus); int best = -1; char name[256] = {};
	static const char* const need[] = { "VK_KHR_acceleration_structure", "VK_KHR_ray_query", "VK_KHR_deferred_host_operations" };
	for (uint32_t i = 0; i < n; i++)
	{
		uint32_t m = 0; EnumerateDeviceExtensionProperties_(gpus[i], nullptr, &m, nullptr); std::vector<VkExtensionProperties> e(m); EnumerateDeviceExtensionProperties_(gpus[i], nullptr, &m, e.data()); int have = 0;
		for (const char* w : need) for (const auto& x : e) if (!strcmp(x.extensionName, w)) { have++; break; }
		VkPhysicalDeviceProperties p; GetPhysicalDeviceProperties_(gpus[i], &p); const int score = have < 3 || p.apiVersion < VK_API_VERSION_1_2 ? -1 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU ? 0 : 1;
		if (score > best) { best = score; v.gpu = gpus[i]; snprintf(name, sizeof(name), "%s", p.deviceName); }
	}
	if (best < 0) return no("this graphics card has no ray tracing (VK_KHR_ray_query)");
	VkPhysicalDeviceAccelerationStructurePropertiesKHR ap = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR }; VkPhysicalDeviceProperties2 p2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &ap }; GetPhysicalDeviceProperties2_(v.gpu, &p2); v.align = ap.minAccelerationStructureScratchOffsetAlignment ? ap.minAccelerationStructureScratchOffsetAlignment : 256;
	GetPhysicalDeviceMemoryProperties_(v.gpu, &v.mem); VkQueueFamilyProperties q[16]; uint32_t qn = 16; GetPhysicalDeviceQueueFamilyProperties_(v.gpu, &qn, q); v.family = ~0u; for (uint32_t i = 0; i < qn && v.family == ~0u; i++) if (q[i].queueFlags & VK_QUEUE_COMPUTE_BIT) v.family = i;
	if (v.family == ~0u) return no("no compute queue");
	const float prio = 1.0f; VkDeviceQueueCreateInfo qc = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qc.queueFamilyIndex = v.family; qc.queueCount = 1; qc.pQueuePriorities = &prio;
	VkPhysicalDeviceRayQueryFeaturesKHR fr = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR }; fr.rayQuery = VK_TRUE; VkPhysicalDeviceAccelerationStructureFeaturesKHR fa = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &fr }; fa.accelerationStructure = VK_TRUE;
	VkPhysicalDeviceVulkan12Features f12 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &fa }; f12.bufferDeviceAddress = VK_TRUE;
	VkDeviceCreateInfo dc = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f12 }; dc.queueCreateInfoCount = 1; dc.pQueueCreateInfos = &qc; dc.enabledExtensionCount = 3; dc.ppEnabledExtensionNames = need;
	if (CreateDevice_(v.gpu, &dc, nullptr, &v.dev)) { v.dev = VK_NULL_HANDLE; return no("the Vulkan device was refused"); }
	GetDeviceQueue_(v.dev, v.family, 0, &v.queue);
	VkCommandPoolCreateInfo pc = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pc.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; pc.queueFamilyIndex = v.family; VkFenceCreateInfo fc = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
	if (CreateCommandPool_(v.dev, &pc, nullptr, &v.pool) || CreateFence_(v.dev, &fc, nullptr, &v.fence)) return no("out of memory");
	VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = v.pool; ca.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ca.commandBufferCount = 1; if (AllocateCommandBuffers_(v.dev, &ca, &v.cmd)) return no("out of memory");
	static const VkDescriptorType types[7] = { VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER };
	VkDescriptorSetLayoutBinding bi[7] = {}; for (uint32_t i = 0; i < 7; i++) { bi[i].binding = i; bi[i].descriptorType = types[i]; bi[i].descriptorCount = 1; bi[i].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT; }
	VkDescriptorSetLayoutCreateInfo sl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; sl.bindingCount = 7; sl.pBindings = bi; if (CreateDescriptorSetLayout_(v.dev, &sl, nullptr, &v.setLayout)) return no("layout refused");
	VkPipelineLayoutCreateInfo pl = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; pl.setLayoutCount = 1; pl.pSetLayouts = &v.setLayout; if (CreatePipelineLayout_(v.dev, &pl, nullptr, &v.layout)) return no("layout refused");
	VkShaderModuleCreateInfo sm = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; sm.codeSize = sizeof(film_rays_spv); sm.pCode = film_rays_spv; VkShaderModule mod; if (CreateShaderModule_(v.dev, &sm, nullptr, &mod)) return no("shader refused");
	VkComputePipelineCreateInfo cp = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO }; cp.stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }; cp.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; cp.stage.module = mod; cp.stage.pName = "main"; cp.layout = v.layout; cp.flags = VK_PIPELINE_CREATE_DISPATCH_BASE_BIT;
	const VkResult r = CreateComputePipelines_(v.dev, VK_NULL_HANDLE, 1, &cp, nullptr, &v.pipe); DestroyShaderModule_(v.dev, mod, nullptr); if (r) return no("pipeline refused");
	const VkDescriptorPoolSize ps[4] = { { VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1 },{ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4 },{ VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1 },{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 } };
	VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = 1; dp.poolSizeCount = 4; dp.pPoolSizes = ps; if (CreateDescriptorPool_(v.dev, &dp, nullptr, &v.descPool)) return no("out of memory");
	VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = v.descPool; da.descriptorSetCount = 1; da.pSetLayouts = &v.setLayout; if (AllocateDescriptorSets_(v.dev, &da, &v.set)) return no("out of memory");
	VkSamplerCreateInfo sc = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sc.magFilter = sc.minFilter = VK_FILTER_LINEAR; sc.addressModeU = sc.addressModeV = sc.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT; if (CreateSampler_(v.dev, &sc, nullptr, &v.sampler)) return no("sampler refused");
	v.ready = v.dirty = true; snprintf(say, max, "%s", name); return true;
}
static const VkBufferUsageFlags USE_AS = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR, USE_SB = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
bool RAY_World(const float* pos, const rayTri_t* tri, const int count)
{
	if (!v.ready || count <= 0) return false;
	v.worldTris = 0; buf_t sp = {}, st = {}; const VkDeviceSize ps = static_cast<VkDeviceSize>(count) * 36, ts = static_cast<VkDeviceSize>(count) * sizeof(rayTri_t);
	bool ok = Make(sp, ps, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true) && Make(st, ts, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true) && Make(v.worldPos, ps, USE_AS | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false) && Make(v.worldTri, ts, USE_SB | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
	if (ok)
	{
		memcpy(sp.map, pos, ps); memcpy(st.map, tri, ts); Begin(); VkBufferCopy c = { 0, 0, ps }; CmdCopyBuffer_(v.cmd, sp.b, v.worldPos.b, 1, &c); c.size = ts; CmdCopyBuffer_(v.cmd, st.b, v.worldTri.b, 1, &c);
		Barrier(VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT); ok = Build(v.fix, v.worldPos.at, static_cast<uint32_t>(count), false, false); ok = Finish() && ok;
	}
	Drop(sp); Drop(st); Drop(v.fix.scratch); if (ok) v.worldTris = count; return ok;
}
bool RAY_Pictures(const uint8_t* rgba, const int size, const int layers)
{
	if (!v.ready || layers <= 0) return false;
	if (v.picsView) DestroyImageView_(v.dev, v.picsView, nullptr); if (v.pics) DestroyImage_(v.dev, v.pics, nullptr); if (v.picsMem) FreeMemory_(v.dev, v.picsMem, nullptr); v.picsView = VK_NULL_HANDLE; v.pics = VK_NULL_HANDLE; v.picsMem = VK_NULL_HANDLE; v.dirty = true;
	VkImageCreateInfo c = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; c.imageType = VK_IMAGE_TYPE_2D; c.format = VK_FORMAT_R8G8B8A8_SRGB; c.extent = { static_cast<uint32_t>(size), static_cast<uint32_t>(size), 1 }; c.mipLevels = 1; c.arrayLayers = static_cast<uint32_t>(layers); c.samples = VK_SAMPLE_COUNT_1_BIT; c.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
	if (CreateImage_(v.dev, &c, nullptr, &v.pics)) return false;
	VkMemoryRequirements r; GetImageMemoryRequirements_(v.dev, v.pics, &r); VkMemoryAllocateInfo a = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; a.allocationSize = r.size; a.memoryTypeIndex = MemType(r.memoryTypeBits, 0, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
	if (AllocateMemory_(v.dev, &a, nullptr, &v.picsMem) || BindImageMemory_(v.dev, v.pics, v.picsMem, 0)) return false;
	VkImageViewCreateInfo vc = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vc.image = v.pics; vc.viewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY; vc.format = c.format; vc.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, c.arrayLayers }; if (CreateImageView_(v.dev, &vc, nullptr, &v.picsView)) return false;
	buf_t s = {}; const VkDeviceSize bytes = static_cast<VkDeviceSize>(size) * size * 4 * layers; if (!Make(s, bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true)) return false; memcpy(s.map, rgba, bytes); Begin();
	VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER }; b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = v.pics; b.subresourceRange = vc.subresourceRange; b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
	CmdPipelineBarrier_(v.cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b); VkBufferImageCopy cp = {}; cp.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, c.arrayLayers }; cp.imageExtent = c.extent; CmdCopyBufferToImage_(v.cmd, s.b, v.pics, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cp);
	b.oldLayout = b.newLayout; b.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; b.srcAccessMask = b.dstAccessMask; b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT; CmdPipelineBarrier_(v.cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
	const bool ok = Finish(); Drop(s); return ok;
}
uint32_t* RAY_Input(const int width, const int height) { const VkDeviceSize n = static_cast<VkDeviceSize>(width) * height; return v.ready && Make(v.in, n * 16, USE_SB, true) && Make(v.out, n * 24, USE_SB, true, true) ? static_cast<uint32_t*>(v.in.map) : nullptr; }
const uint32_t* RAY_Trace(const rayParams_t& p, const float* pos, const rayTri_t* tri, const int count)
{
	if (!v.ready || !v.worldTris || !v.in.map || !v.picsView) return nullptr;
	const int n = count > 0 ? count : 1; if (!Make(v.dynPos, static_cast<VkDeviceSize>(n) * 36, USE_AS, true) || !Make(v.dynTri, static_cast<VkDeviceSize>(n) * sizeof(rayTri_t), USE_SB, true) || !Make(v.params, sizeof(p), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true) || !Make(v.inst0, 2 * sizeof(VkAccelerationStructureInstanceKHR), USE_AS, true)) return nullptr;
	if (count > 0) { memcpy(v.dynPos.map, pos, static_cast<size_t>(count) * 36); memcpy(v.dynTri.map, tri, static_cast<size_t>(count) * sizeof(rayTri_t)); }
	memcpy(v.params.map, &p, sizeof(p)); if (!Begin()) return nullptr;
	if (count > 0) { if (!Build(v.dyn, v.dynPos.at, static_cast<uint32_t>(count), false, true)) return nullptr; Barrier(VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR); }
	auto* in = static_cast<VkAccelerationStructureInstanceKHR*>(v.inst0.map);
	for (int i = 0; i < 2; i++) { VkAccelerationStructureInstanceKHR x = {}; x.transform.matrix[0][0] = x.transform.matrix[1][1] = x.transform.matrix[2][2] = 1.0f; x.instanceCustomIndex = static_cast<uint32_t>(i); x.mask = 0xff; x.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR; x.accelerationStructureReference = i ? v.dyn.at : v.fix.at; in[i] = x; }
	if (!Build(v.top, v.inst0.at, count > 0 ? 2 : 1, true, true)) return nullptr;
	Barrier(VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR);
	if (v.dirty)
	{
		VkWriteDescriptorSetAccelerationStructureKHR wa = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR }; wa.accelerationStructureCount = 1; wa.pAccelerationStructures = &v.top.as; VkDescriptorImageInfo di = { v.sampler, v.picsView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
		VkDescriptorBufferInfo bi[6] = { {}, { v.worldTri.b, 0, VK_WHOLE_SIZE }, { v.dynTri.b, 0, VK_WHOLE_SIZE }, { v.params.b, 0, sizeof(p) }, { v.in.b, 0, VK_WHOLE_SIZE }, { v.out.b, 0, VK_WHOLE_SIZE } }; VkWriteDescriptorSet w[7] = {};
		for (uint32_t i = 0; i < 7; i++) { w[i] = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w[i].dstSet = v.set; w[i].dstBinding = i; w[i].descriptorCount = 1; w[i].descriptorType = i == 0 ? VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR : i == 3 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : i == 6 ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; if (i == 0) w[i].pNext = &wa; else if (i == 6) w[i].pImageInfo = &di; else w[i].pBufferInfo = &bi[i]; }
		UpdateDescriptorSets_(v.dev, 7, w, 0, nullptr); v.dirty = false;
	}
	// in bands: Windows takes the graphics card away from anyone who keeps it for two seconds
	const uint32_t across = (static_cast<uint32_t>(p.width) + 7) / 8, down = (static_cast<uint32_t>(p.height) + 7) / 8, band = 32;
	for (uint32_t y = 0; y < down; y += band)
	{
		if (y && (!Finish() || !Begin())) return nullptr;
		CmdBindPipeline_(v.cmd, VK_PIPELINE_BIND_POINT_COMPUTE, v.pipe); CmdBindDescriptorSets_(v.cmd, VK_PIPELINE_BIND_POINT_COMPUTE, v.layout, 0, 1, &v.set, 0, nullptr); CmdDispatchBase_(v.cmd, 0, y, 0, across, down - y < band ? down - y : band, 1);
	}
	Barrier(VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT);
	return Finish() ? static_cast<const uint32_t*>(v.out.map) : nullptr;
}
uint32_t RAY_Oct(const float* n)
{
	const float s = fabsf(n[0]) + fabsf(n[1]) + fabsf(n[2]) + 1e-9f; float x = n[0] / s, y = n[1] / s; if (n[2] < 0.0f) { const float a = (1.0f - fabsf(y)) * (x >= 0.0f ? 1.0f : -1.0f), b = (1.0f - fabsf(x)) * (y >= 0.0f ? 1.0f : -1.0f); x = a; y = b; }
	const auto q = [](const float f) { return static_cast<uint32_t>(static_cast<uint16_t>(static_cast<int16_t>(lrintf((f < -1.0f ? -1.0f : f > 1.0f ? 1.0f : f) * 32767.0f)))); }; return q(x) | q(y) << 16;
}
