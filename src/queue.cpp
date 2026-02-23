#include "queue.hpp"
#include "command_buffer.hpp"

std::unordered_map<VkQueue, std::shared_ptr<struct queue>> queuesMap;

static void
track_queue(VkQueue handle, struct device *dev)
{
	if (handle == VK_NULL_HANDLE || !dev)
		return;

	auto queue = std::make_shared<struct queue>();
	queue->handle = handle;
	queue->device = dev;

	queuesMap[handle] = queue;
}

static void
track_submit_command_buffers(uint32_t submitInfoCount,
							 const VkSubmitInfo *pSubmitInfos,
							 struct fence *f)
{
	if (!pSubmitInfos)
		return;

	for (uint32_t i = 0; i < submitInfoCount; i++) {
		VkSubmitInfo submit_info = pSubmitInfos[i];
		for (uint32_t j = 0; j < submit_info.commandBufferCount; j++) {
			struct command_buffer *cb = get_command_buffer(submit_info.pCommandBuffers[j]);
			if (cb)
				cb->fence = f;
		}
	}
}

static void
track_submit2_command_buffers(uint32_t submitInfoCount,
							  const VkSubmitInfo2 *pSubmits,
							  struct fence *f)
{
	if (!pSubmits)
		return;

	for (uint32_t i = 0; i < submitInfoCount; i++) {
		VkSubmitInfo2 submit_info = pSubmits[i];
		for (uint32_t j = 0; j < submit_info.commandBufferInfoCount; j++) {
			struct command_buffer *cb = get_command_buffer(submit_info.pCommandBufferInfos[j].commandBuffer);
			if (cb)
				cb->fence = f;
		}
	}
}

#ifdef VK_KHR_synchronization2
static void
track_submit2_khr_command_buffers(uint32_t submitInfoCount,
								  const VkSubmitInfo2KHR *pSubmits,
								  struct fence *f)
{
	if (!pSubmits)
		return;

	for (uint32_t i = 0; i < submitInfoCount; i++) {
		VkSubmitInfo2KHR submit_info = pSubmits[i];
		for (uint32_t j = 0; j < submit_info.commandBufferInfoCount; j++) {
			struct command_buffer *cb = get_command_buffer(submit_info.pCommandBufferInfos[j].commandBuffer);
			if (cb)
				cb->fence = f;
		}
	}
}
#endif

struct queue *
get_queue(VkQueue queue) {
	auto it = queuesMap.find(queue);
	if (it == queuesMap.end())
		return nullptr;

	return it->second.get();
}

VK_LAYER_EXPORT void VKAPI_CALL
BCnLayer_GetDeviceQueue(VkDevice device,
						uint32_t queueFamilyIndex,
						uint32_t queueIndex,
						VkQueue *pQueue)
{
	scoped_lock l(global_lock);
	
	struct device *dev = get_device(device);
	if (!dev || !pQueue)
		return;

	dev->table.GetDeviceQueue(device, queueFamilyIndex, queueIndex, pQueue);
	track_queue(*pQueue, dev);
}

VK_LAYER_EXPORT void VKAPI_CALL
BCnLayer_GetDeviceQueue2(VkDevice device,
						 const VkDeviceQueueInfo2 *pQueueInfo,
						 VkQueue *pQueue)
{
	scoped_lock l(global_lock);
	
	struct device *dev = get_device(device);
	if (!dev || !pQueue || !pQueueInfo)
		return;

	if (dev->GetDeviceQueue2)
		dev->GetDeviceQueue2(device, pQueueInfo, pQueue);
	else
		dev->table.GetDeviceQueue(device, pQueueInfo->queueFamilyIndex, pQueueInfo->queueIndex, pQueue);
	
	track_queue(*pQueue, dev);
}

VK_LAYER_EXPORT VkResult VKAPI_CALL
BCnLayer_QueueSubmit(VkQueue queue,
					 uint32_t submitInfoCount,
					 const VkSubmitInfo *pSubmitInfos,
					 VkFence fence)
{
	scoped_lock l(global_lock);

	struct queue *q = get_queue(queue);
	if (!q || !q->device)
		return VK_ERROR_INITIALIZATION_FAILED;

	struct fence *f = get_fence(fence);
	track_submit_command_buffers(submitInfoCount, pSubmitInfos, f);

	return q->device->table.QueueSubmit(queue, submitInfoCount, pSubmitInfos, fence);
}

VK_LAYER_EXPORT VkResult VKAPI_CALL
BCnLayer_QueueSubmit2(VkQueue queue,
					  uint32_t submitInfoCount,
					  const VkSubmitInfo2 *pSubmits,
					  VkFence fence)
{
	scoped_lock l(global_lock);

	struct queue *q = get_queue(queue);
	if (!q || !q->device)
		return VK_ERROR_INITIALIZATION_FAILED;

	struct fence *f = get_fence(fence);
	track_submit2_command_buffers(submitInfoCount, pSubmits, f);

	if (q->device->table.QueueSubmit2)
		return q->device->table.QueueSubmit2(queue, submitInfoCount, pSubmits, fence);

#ifdef VK_KHR_synchronization2
	if (q->device->QueueSubmit2KHR)
		return q->device->QueueSubmit2KHR(queue,
										  submitInfoCount,
										  reinterpret_cast<const VkSubmitInfo2KHR *>(pSubmits),
										  fence);
#endif

	return VK_ERROR_EXTENSION_NOT_PRESENT;
}

#ifdef VK_KHR_synchronization2
VK_LAYER_EXPORT VkResult VKAPI_CALL
BCnLayer_QueueSubmit2KHR(VkQueue queue,
						 uint32_t submitInfoCount,
						 const VkSubmitInfo2KHR *pSubmits,
						 VkFence fence)
{
	scoped_lock l(global_lock);

	struct queue *q = get_queue(queue);
	if (!q || !q->device)
		return VK_ERROR_INITIALIZATION_FAILED;

	struct fence *f = get_fence(fence);
	track_submit2_khr_command_buffers(submitInfoCount, pSubmits, f);

	if (q->device->QueueSubmit2KHR)
		return q->device->QueueSubmit2KHR(queue, submitInfoCount, pSubmits, fence);

	if (q->device->table.QueueSubmit2)
		return q->device->table.QueueSubmit2(queue,
											 submitInfoCount,
											 reinterpret_cast<const VkSubmitInfo2 *>(pSubmits),
											 fence);

	return VK_ERROR_EXTENSION_NOT_PRESENT;
}
#endif
