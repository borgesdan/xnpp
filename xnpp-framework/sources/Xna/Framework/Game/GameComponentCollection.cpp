#include "Xna/Framework/Game/Game.hpp"
#include <Xna/CSharp/Exception.hpp>
#include <algorithm>

namespace Xna {
	void GameComponentCollection::InsertItem(size_t index, IGameComponent* item) {
		if (base::IndexOf(item) != -1)
			return;
		
		base::InsertItem(index, item);		

		OnComponentAdded(GameComponentCollectionEventArgs(item));
	}

	void GameComponentCollection::RemoveItem(size_t index) {
		auto gameComponent = (*this)[index];

		base::RemoveItem(index);	

		OnComponentRemoved(GameComponentCollectionEventArgs(gameComponent));
	}
	void GameComponentCollection::SetItem(size_t index, IGameComponent* item) {
		return;
	}

	void GameComponentCollection::ClearItems() {
		for(size_t index = 0; index < Count(); ++index)
			OnComponentRemoved(GameComponentCollectionEventArgs((*this)[index]));

		ClearItems();
	}	
}