#### Umbra Visualization Module

The main goal of the Umbra Visualization Module is to be as fast as possible while also being 
extendible for future users of the library. 

You should be able to dynamically add/remove/modify meshes from the start.

The goal of Umbra is to cast a "shadow" on the scene. If the scene object is removed, visualization should automatically
deallocate.

For example:

A user of the library can order the drawing of objects. Dynamically add shaders to objects. Enable/disable layers and
renderpasses.

Hopefully it can utilize the speed of Vulkan while providing a no-nonsense API to help artists and programmers create
what they want.


The module is divided into four core parts:

1. Core - This contains non graphics objects that comprise the foundation of umbra.
2. Geometry - This contains geometry specific objects: meshes, generative meshes, etc.
3. Graphics - Contains graphics API object abstractions
  1. Buffer
    * The buffer should be created and destroyed, possibly unmapped and mapped to read/write from.
    * There should be a way to access the raw data if need be
  2. Device
    * The device is sort of a hardware specific abstraction, more related to vulkan
    * Should contain debug info
    * The parent of graphics API objects
  3. Draw Queue
    * The queue should either take graphics commands
    * The queue should possibly organize by layer
    * Need to decide whether to draw by material or by layer
    * Possibly layer is just for toggling enable/disable
  4. Layer
    * Abstraction for checking whether an object should be drawn or not
    * Possibly decides which objects are drawn on top of each other
  5. Pipeline
    * Pipeline should be a child of a shader. It contains all the internals of mapping bindings.
    * Creating a shader should be simple
    * Shader.addBinding etc
  6. Renderpass
    * Renderpass should be attached to a pipeline
  7. Scene (View?)
    * Represents the actual framebuffer attachments, (possibly memory manager), objects maps
  8. Shader (Possibly compute)
    *
    
   
 
 #### Third-Party Libraries
 
 AixLog
 
 GLM
 
 Vulkan Memory Allocator