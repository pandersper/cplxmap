export module control:runtime;

import model;
import std;

export {
  
  class Exception 
  {
  public:
    
    explicit Exception(std::string_view message = "Exception > ") : m_message {message}
    {}
    
    std::string_view what() const noexcept
    {
      return m_message;
    }
  
  private:
    std::string m_message;
  };

  class ManagerException : public Exception
  {
  public:

    static inline bool M_MANAGER_RESTARTABLE { true };
    
    explicit ManagerException(std::string_view  message = "ManagerExcepction > ") : Exception(message)
    {}
    
    bool IsRestartable() const noexcept
    {
      return M_MANAGER_RESTARTABLE;
    }

    void CheckRestartable()
    {
      if (M_MANAGER_RESTARTABLE) // suspecting variable is erronoius
	{
	  std::cout <<  "Trying to see if manager really is restartable... ";
	  
	  std::this_thread::sleep_for(std::chrono::seconds(1));
	  std::cout <<  "... ";
	  
	  std::this_thread::sleep_for(std::chrono::seconds(1));
	  std::cout <<  ".. ";
	  
	  std::this_thread::sleep_for(std::chrono::seconds(1));
	  std::cout <<  ".\n";				  
	}
    }
  };    
  
  class GUIException : public Exception
  {
  public:

    static inline bool M_GUI_RESTARTABLE { true };

    explicit GUIException(std::string_view message = "GUIException > ") : Exception{message}
    {}
    
    bool IsRestartable() const noexcept 
    {
      return M_GUI_RESTARTABLE;
    }

    void CheckRestartable()
    {
      if (M_GUI_RESTARTABLE) // suspecting variable is erronoius
	{
	  std::cout <<  "Trying to see if GUI really is restartable... ";
	  
	  std::this_thread::sleep_for(std::chrono::seconds(1));
	  std::cout <<  "... ";
	  
	  std::this_thread::sleep_for(std::chrono::seconds(1));
	  std::cout <<  ".. ";
	  
	  std::this_thread::sleep_for(std::chrono::seconds(1));
	  std::cout <<  ".\n";				  
	}
    }
  };

  class GLException : public Exception
  {
  public:
    explicit GLException(std::string_view message = "GLException > ") : Exception{message}
    {}    
  };

}
