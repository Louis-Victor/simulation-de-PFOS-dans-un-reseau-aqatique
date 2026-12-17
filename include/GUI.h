#ifndef GUI_H
#define GUI_H

class Window;

class GUI{
	private:
		float main_scale;

		bool init(Window* window);
	public:
		explicit GUI(Window* window);
		~GUI();

		void beginFrame();
		void cancelFrame();
		void endFrame();

		GUI(const GUI&) = delete;
		GUI& operator=(const GUI&) = delete;

		bool wantsMouse() const;
		bool wantsKeyboard() const;
};

#endif
